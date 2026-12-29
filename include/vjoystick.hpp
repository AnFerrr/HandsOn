#ifndef VJOYSTICK_HPP
#define VJOYSTICK_HPP

#include "joystick.hpp"
#include "libevdev-1.0/libevdev/libevdev.h"
#include <libevdev-1.0/libevdev/libevdev-uinput.h>

namespace HandsOn {
    class VJoystick : public Joystick {
        public:
            VJoystick(std::string name, short naxes, short nbuttons, int id);
            ~VJoystick();

            int Initialize();

            virtual void Update() override;
            virtual void SetInputValue(Input& input) override;
            int GetVID();

            void SetAxisCount(int count) {
                this->naxes = count;
            };
            void SetButtonCount(int count) {
                this->nbuttons = count;
            };

        private:
            // TODO: this variable is useless in this state
            struct libevdev* evdev;
            struct libevdev_uinput* uidev;
            int vid = 0;
    };
}

#endif // VJOYSTICK_HPP
