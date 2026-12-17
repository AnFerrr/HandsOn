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
            std::string path; 
            int fd;
    };
}

#endif // EVDEV_JOYSTICK_HPP
