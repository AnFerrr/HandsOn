#include <fcntl.h>
#include <filesystem>
#include <thread>
#include <unistd.h>
#include <iostream>
#include <algorithm>

#include "../include/evdev_joystick.hpp"
#include "../include/context.hpp"
#include "libevdev/libevdev.h"

#define MAX_EVENTS 20

std::vector<short> supported_input_types = {EV_ABS, EV_KEY};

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


    std::string get_event_path_from_js(const std::string& file_path) {
        std::string js_name = file_path.substr(file_path.find_last_of("/\\") + 1);
        std::filesystem::path sys_device = std::filesystem::path("/sys/class/input") / js_name / "device";

        if (!std::filesystem::exists(sys_device))
            return "";

        for (const auto& entry : std::filesystem::directory_iterator(sys_device)) {
            std::string filename = entry.path().filename().string();
            if (filename.rfind("event", 0) == 0) {
                return "/dev/input/" + filename;
            }
        }

        return "";
    }

    /*
     * TODO: Create inputs depending on actual capabilities instead
     * of just creating as many as the real hardware has.
     * has some inputs code might actually be disabled.
     * + consider making hats a different input too.
     */
    std::shared_ptr<EvJoystick> EvJoystick::CreateEvJoystick(
            const std::string& file_path,
            Context& context) {
        std::string name = "";
        struct libevdev* dev = nullptr;
        int fd = -1, rc = 0;

        std::string test = get_event_path_from_js(file_path);

        for (int attempt = 0; attempt < 100; ++attempt) {
            fd = open(test.c_str(), O_RDONLY | O_NONBLOCK);
            if (fd >= 0 || errno != EACCES) {
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }

        if (fd < 0) {
            std::cerr << "error opening joystick: " << errno << " " <<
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

        rc = libevdev_grab(dev, libevdev_grab_mode::LIBEVDEV_GRAB);
        if (rc < 0) {
            std::cerr << "error grabbing device: " << -rc << " " <<
                strerror(-rc) << std::endl;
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
}
