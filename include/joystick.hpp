#ifndef JOYSTICK_HPP
#define JOYSTICK_HPP

#include <iostream>
#include <string>
#include <map>

#include "input.hpp"

namespace HandsOn {
    typedef std::unordered_map<short, std::map<short, Input>> InputList;
    class Context;

    class Joystick {
        public:
            Joystick(std::string& name, short naxes, short nbuttons, bool is_virtual);

            virtual void Update() = 0;
            // TODO: Rename/rework this
            virtual void SetInputValue(Input& input) = 0;

            const std::string& GetName() const {
                return this->name;
            };
            void SetName(std::string name) {
                this->name = name;
            };

            short GetAxesCount() const {
                return this->naxes;
            };
            // TODO: SetAxesCount(), for vjoystick editing purposes

            short GetButtonsCount() const {
                return this->nbuttons;
            };
            // TODO: SetButtonCount(), for vjoystick editing purposes

            // TODO: I'd like this to be removed
            std::map<short, Input>& GetInputsByType(int type) {
                return this->inputs[type];
            };
            InputList& GetInputs() {
                return this->inputs;
            };
            Input& GetInput(short type, int id) {
                std::cout << "Type: " << type << " Id: " << id << std::endl;
                return this->inputs.at(type).at(id);
            };
            short GetInputCount() const {
                return this->inputs.size();
            };

            bool IsVirtual() const {
                return this->is_virtual;
            };

            void MarkForDeletion() {
                marked_for_deletion = true;
            };
            bool GetDeletionStatus() {
                return marked_for_deletion;
            };

        private:
            bool marked_for_deletion = false;
            std::string name = "N/A";
            short naxes = 4;
            short nbuttons = 30;
            InputList inputs;
            bool is_virtual = false;
    };
}

#endif // JOYSTICK_HPP
