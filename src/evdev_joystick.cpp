#include <fcntl.h>
#include <filesystem>
#include <thread>
#include <unistd.h>
#include <iostream>
#include <algorithm>
#include <limits.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/capability.h>

#include "../include/evdev_joystick.hpp"
#include "../include/context.hpp"
#include "libevdev/libevdev.h"

#define MAX_EVENTS 20

std::vector<short> supported_input_types = {EV_ABS, EV_KEY};
using namespace std::filesystem;

namespace HandsOn {
    EvJoystick::EvJoystick(
        std::string& name,
        short naxes,
        short nbuttons,
        struct libevdev* dev)
        : Joystick(name, naxes, nbuttons, false), dev(dev) {}
    EvJoystick::~EvJoystick() {
        close(this->fd);
        libevdev_free(this->dev);
    }

    static short get_event_type_count(struct libevdev* dev, unsigned int type) {
        short count = 0;

        if (libevdev_has_event_type(dev, type)) {
            for (int i = 0; i < libevdev_event_type_get_max(type); i++)
                if (libevdev_has_event_code(dev, type, i))
                    count++;
        }

        return count;
    }

    std::string get_input_number_from_device(const std::string& file_path) {
        std::filesystem::path sys_device = std::filesystem::path(file_path) / "input";

        if (!std::filesystem::exists(sys_device)) {
            return "";
        }

        for (const auto& entry : std::filesystem::directory_iterator(sys_device)) {
            std::string filename = entry.path().filename().string();
            if (filename.rfind("input", 0) == 0) {
                return filename;
            }
        }

        return "";
    }

    std::string get_event_path_from_device(const std::string& file_path) {
        std::filesystem::path sys_device =
            std::filesystem::path(file_path) / "input" / get_input_number_from_device(file_path);

        if (!std::filesystem::exists(sys_device)) {
            return "";
        }

        for (const auto& entry : std::filesystem::directory_iterator(sys_device)) {
            std::string filename = entry.path().filename().string();
            if (filename.rfind("event", 0) == 0) {
                return "/dev/input/" + filename;
            }
        }

        return "";
    }

    std::string get_hidraw_path_from_device(const std::string& file_path) {
        std::filesystem::path sys_device = std::filesystem::path(file_path) / "hidraw";

        if (!std::filesystem::exists(sys_device)) {
            return "";
        }

        for (const auto& entry : std::filesystem::directory_iterator(sys_device)) {
            std::string filename = entry.path().filename().string();
            if (filename.rfind("hidraw", 0) == 0) {
                return "/dev/" + filename;
            }
        }

        return "";
    }

    std::string get_device_path(const std::string& joystick_path) {
        std::string js_name = joystick_path.substr(joystick_path.find_last_of("/\\") + 1);
        std::filesystem::path js_device_path = std::filesystem::path("/sys/class/input") / js_name / "device";

        if (!std::filesystem::exists(js_device_path)) {
            std::cerr << "error finding device in sys/class/input: " << errno << " " <<
                strerror(errno) << std::endl;
            return "";
        }
        std::string js_device_str = js_device_path.string();

        char* js_device_realpath = realpath(js_device_str.c_str(), NULL);

        if (!js_device_realpath) {
            std::cerr << "error finding joystick device's directory realpath: " << errno << " " <<
                strerror(errno) << std::endl;
            return "";
        }

        std::string device_path = js_device_realpath;
        device_path.append("/device");
        
        return device_path;
    }

    /*
     * TODO: consider making hats a different input.
     */
    std::shared_ptr<EvJoystick> EvJoystick::CreateEvJoystick(
            const std::string& file_path,
            Context& context) {
        std::string name = "";
        struct libevdev* dev = nullptr;
        int fd = -1, rc = -1 ;

        std::string device_path = get_device_path(file_path);
        std::string event_path = get_event_path_from_device(device_path);
        std::string hidraw_path = get_hidraw_path_from_device(device_path);

        for (int attempt = 0; attempt < 100; ++attempt) {
            fd = open(event_path.c_str(), O_RDONLY | O_NONBLOCK);
            if (fd >= 0 || errno != EACCES)
               break;

            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }

        if (fd < 0) {
            std::cerr << "error opening joystick event: " << errno << " " <<
                strerror(errno) << std::endl;
            return nullptr;
        }

        rc = libevdev_new_from_fd(fd, &dev);
        if (rc < 0) {
            std::cerr << "error creating device from fd: " << -rc << " " <<
                strerror(-rc) << std::endl;
            close(fd);
            return nullptr;
        }

        name = libevdev_get_name(dev);

        if ((libevdev_get_id_vendor(dev) == 0x28de
                && libevdev_get_id_product(dev) == 0x11ff)
                || context.ContainsJoystick(name)) {
            libevdev_free(dev);
            close(fd);
            return nullptr;
        }

        int max_abs = get_event_type_count(dev, EV_ABS);
        int max_key = get_event_type_count(dev, EV_KEY);

        std::shared_ptr<EvJoystick> ev_joy(new EvJoystick(name, max_abs, max_key, dev));
        auto& inputs = ev_joy->GetInputs();

        for(const auto& type : supported_input_types) {
            if (libevdev_has_event_type(dev, type)) {
                inputs[type];

                for(int i = 0; i < libevdev_event_type_get_max(type); i++) {
                    if (libevdev_has_event_code(dev, type, i) == 1)
                        inputs[type].try_emplace(i, nullptr, i, -42, type);
                }
            }
        }

        for(auto& input : ev_joy->GetInputs().at(EV_ABS)) {
            const input_absinfo* abs_info = libevdev_get_abs_info(dev, input.first);
            input.second.SetAbsMinimumValue(abs_info->minimum);
            input.second.SetAbsMaximumValue(abs_info->maximum);
            float neutral_value = (input.second.GetAbsMaximumValue() - input.second.GetAbsMinimumValue()) / 2;
            input.second.SetRawValue(neutral_value);
        }

        ev_joy->fd = fd;
        ev_joy->SetEventPath(event_path);
        ev_joy->SetJsxPath(file_path);
        ev_joy->SetHidrawPath(hidraw_path);

        return ev_joy;
    }

    // TODO: Redo when proper capabilities are respected
    void EvJoystick::HandleInputEvent(struct input_event& ev) {
            Input* input = nullptr;

            auto it = std::find(supported_input_types.begin(),
                        supported_input_types.end(),
                        ev.type);

            if (it != supported_input_types.end())
                input = &this->GetInput(ev.type, ev.code);

            if (input)
                input->SetRawValue(ev.value);
    };

    void EvJoystick::HandleInputSynDropped(struct libevdev *dev) {
        struct input_event ev;
        int rc = LIBEVDEV_READ_STATUS_SYNC;

        int timeout = 100;
        while (rc == LIBEVDEV_READ_STATUS_SYNC && timeout < 100) {
            timeout++;
            rc = libevdev_next_event(dev, LIBEVDEV_READ_FLAG_SYNC, &ev);
            if (rc < 0) {
                if (rc != -EAGAIN)
                    std::cerr << "error handling ev syn dropped event: " << -rc << " " << strerror(-rc) << std::endl;
                return;
            }

            this->HandleInputEvent(ev);
        }
    }

    void EvJoystick::Update() {
        struct input_event ev;
        int rc = 0;

        for (int i = 0; i < MAX_EVENTS && rc != -EAGAIN; i++) {
            rc = libevdev_next_event(this->dev, LIBEVDEV_READ_FLAG_NORMAL, &ev);

            if (rc == LIBEVDEV_READ_STATUS_SYNC)
                this->HandleInputSynDropped(dev);
            else if (rc == LIBEVDEV_READ_STATUS_SUCCESS)
                this->HandleInputEvent(ev);
            else if (rc == -ENODEV && !this->GetDeletionStatus()) {
                std::cerr << "device has been removed: " << -rc << " " << strerror(-rc) << std::endl;
                std::cerr << this->GetName() << " " << this->GetUniq()
                    << " marked for deletion" << std::endl;
                this->MarkForDeletion();
            }
            else if (rc < 0 && rc != -EAGAIN && rc != -ENODEV)
                std::cerr << "error reading ev events: " << -rc << " " << strerror(-rc) << std::endl;
        }
    }

    void EvJoystick::Lock() {
        is_locked = true;
        original_event_permissions = (unsigned int)status(event_path).permissions();
        original_hidraw_permissions = (unsigned int)status(hidraw_path).permissions();
        original_jsx_permissions = (unsigned int)status(jsx_path).permissions();

        cap_t caps = cap_get_proc();
        cap_value_t cap_list[1] = { CAP_FOWNER };

        cap_set_flag(caps, CAP_EFFECTIVE, 1, cap_list, CAP_SET);
        cap_set_proc(caps);

        std::filesystem::permissions(event_path, (perms)0, perm_options::replace);
        std::filesystem::permissions(hidraw_path, (perms)0, perm_options::replace);
        std::filesystem::permissions(jsx_path, (perms)0, perm_options::replace);

        cap_set_flag(caps, CAP_EFFECTIVE, 1, cap_list, CAP_CLEAR);
        cap_set_proc(caps);
        cap_free(caps);
    }
    void EvJoystick::Unlock() {
        is_locked = false;

        cap_t caps = cap_get_proc();
        cap_value_t cap_list[1] = { CAP_FOWNER };

        cap_set_flag(caps, CAP_EFFECTIVE, 1, cap_list, CAP_SET);
        cap_set_proc(caps);

        std::filesystem::permissions(event_path, (perms)original_event_permissions, perm_options::replace);
        std::filesystem::permissions(hidraw_path, (perms)original_hidraw_permissions, perm_options::replace);
        std::filesystem::permissions(jsx_path, (perms)original_jsx_permissions, perm_options::replace);

        cap_set_flag(caps, CAP_EFFECTIVE, 1, cap_list, CAP_CLEAR);
        cap_set_proc(caps);
        cap_free(caps);
    }
    void EvJoystick::SetLock(bool lock) {
        if (lock)
            this->Lock();
        else
            this->Unlock();
    }
}
