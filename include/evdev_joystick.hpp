#ifndef EVDEV_JOYSTICK_HPP
#define EVDEV_JOYSTICK_HPP

#include <string>
#include <unistd.h>

#include "joystick.hpp"

namespace HandsOn {
    class EvJoystick : public Joystick {
        public:
            ~EvJoystick();
            static std::shared_ptr<EvJoystick> CreateEvJoystick(
                    const std::string& file_path,
                    Context& context);

            virtual void Update() override;
            virtual void SetInputValue(Input& input) override {};

            void SetEventPath(const std::string& path) {
                this->event_path = path;
            };
            void SetJsxPath(const std::string& path) {
                this->jsx_path = path;
            };
            void SetHidrawPath(const std::string& path) {
                this->hidraw_path = path;
            };
            void Lock();
            void Unlock();
            void SetLock(bool locked);
            bool IsLocked() {
                return this->is_locked;
            };

            const char* GetUniq() {
                return libevdev_get_uniq(dev);
            };

        private:
            EvJoystick(
                    std::string& name,
                    short naxes,
                    short nbuttons,
                    struct libevdev* dev);

            void HandleInputEvent(struct input_event& ev);
            void HandleInputSynDropped(struct libevdev *dev);

        private:
            struct libevdev* dev;

            bool is_locked = false;
            unsigned int original_event_permissions;
            unsigned int original_hidraw_permissions;
            unsigned int original_jsx_permissions;

            std::string event_path;
            std::string jsx_path;
            std::string hidraw_path;

            int fd;
    };
}

#endif // EVDEV_JOYSTICK_HPP
