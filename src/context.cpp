#include <algorithm>
#include <filesystem>
#include <sys/capability.h>

#include "../include/context.hpp"
#include "../include/evdev_joystick.hpp"

namespace HandsOn {
    void Context::AddJoystick(std::shared_ptr<Joystick> joystick) {
        this->js_list.push_back(std::move(joystick));
    }
    void Context::AddVJoystick(std::shared_ptr<VJoystick> vjoystick) {
        this->vjs_list.push_back(std::move(vjoystick));
    }

    bool Context::ContainsHWJoystick(const std::string& name) const {
        auto comp = [&](std::shared_ptr<HandsOn::Joystick> c_joystick) {
            return c_joystick->GetName() == name;
        };

        auto it = std::find_if(js_list.begin(),
                js_list.end(), comp);
        if (it != js_list.end())
            return true;

        return false;
    }
    bool Context::ContainsVJoystick(const std::string& name) const {
        auto comp = [&](std::shared_ptr<HandsOn::Joystick> c_joystick) {
            return c_joystick->GetName() == name;
        };

        auto it = std::find_if(vjs_list.begin(),
                vjs_list.end(), comp);
        if (it != vjs_list.end())
            return true;

        return false;
    }
    bool Context::ContainsJoystick(const std::string& name) const {
        return ContainsHWJoystick(name) || ContainsVJoystick(name);
    }

    void Context::RemoveJoystick(int joystick_index) {
        js_list.erase(js_list.begin() + joystick_index);
    };
    void Context::RemoveJoystick(std::string joystick_name) {
        auto it = std::find_if(this->js_list.begin(), this->js_list.end(),
                [&joystick_name](const std::shared_ptr<Joystick>& js) {
                return js && js->GetName() == joystick_name;
                });

        this->js_list.erase(it);
    };
    void Context::RemoveVJoystick(int vjoystick_index) {
        for (auto& joystick : this->js_list) {
            for (auto& input_map : joystick->GetInputs()) {
                for (auto& input_tuple : input_map.second) {
                    auto& input = input_tuple.second;
                    if (input.GetDestinationJoystick() == vjs_list[vjoystick_index]) {
                        input.Clear();
                    }
                }
            }
        }

        vjs_list.erase(vjs_list.begin() + vjoystick_index);
    };
    void Context::CleanupMarkedJoysticks() {
        for (int i = 0; i < vjs_list.size(); i++)
            if (vjs_list[i]->GetDeletionStatus())
                RemoveVJoystick(i);

        for (int i = 0; i < js_list.size(); i++)
            if (js_list[i]->GetDeletionStatus())
                RemoveJoystick(i);
    };

    void Context::CreateInitialJSList() {
        std::string js_dir_path = "/dev/input";
        for (const auto& entry : std::filesystem::directory_iterator(js_dir_path)) {
            if (entry.path().filename().string().rfind("js", 0) == 0) {
                std::string js_path = entry.path().string();
                auto joystick = HandsOn::EvJoystick::CreateEvJoystick(js_path, *this);
                if (joystick)
                    this->AddJoystick(joystick);
            }
        }
    };

    bool Context::HasFOwnerCapability() {
        cap_t caps = cap_get_proc();
        cap_value_t cap_list[1] = { CAP_FOWNER };

        cap_set_flag(caps, CAP_EFFECTIVE, 1, cap_list, CAP_SET);
        cap_set_proc(caps);

        if (!caps) {
            throw std::runtime_error("cap_get_proc failed");
        }

        cap_flag_value_t value;
        if (cap_get_flag(caps, CAP_FOWNER, CAP_PERMITTED, &value) != 0) {
            cap_free(caps);
            throw std::runtime_error("cap_get_flag failed");
        }

        cap_free(caps);
        return value == CAP_SET;
    }
}
