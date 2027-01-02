#ifndef CONTEXT_HPP
#define CONTEXT_HPP

#include "../include/joystick.hpp"
#include "SDL3/SDL.h"
#include "SDL3/SDL_joystick.h"
#include <SDL3/SDL_stdinc.h>
#include "../include/vjoystick.hpp"
#include "../include/config.hpp"

namespace HandsOn {
    // TODO: Make vj_list and j_list a single list
    class Context {
        public:
            void SetWindow(SDL_Window* window) {
                this->window = window;
            };
            SDL_Window* GetWindow() { return window; };
            SDL_Window* GetWindow() const { return window; };

            void SetGLContext(SDL_GLContext& gl_context) {
                this->gl_context = gl_context;
            };
            SDL_GLContext& GetGLContext() { return gl_context; };

            void AddJoystick(std::shared_ptr<Joystick> joystick);
            void AddVJoystick(std::shared_ptr<VJoystick> vjoystick);

            void RemoveJoystick(int joystick_index);
            void RemoveJoystick(std::string joystick_name);
            void RemoveVJoystick(int vjoystick_index);
            void CleanupMarkedJoysticks();
            void ClearVJoysticks() {
                for (int i = vjs_list.size() - 1; i >= 0; i--)
                    RemoveVJoystick(i);
            };
            void MarkJoystickForDeletion(int i) {
                js_list[i]->MarkForDeletion();
            };
            void MarkVJoystickForDeletion(int i) {
                vjs_list[i]->MarkForDeletion();
            };

            int JSCount() { return js_list.size(); };
            int VJSCount() { return vjs_list.size(); };

            bool ContainsHWJoystick(const std::string& name) const;
            bool ContainsVJoystick(const std::string& name) const;
            bool ContainsJoystick(const std::string& name) const;

            const std::vector<std::shared_ptr<Joystick>>& GetJSList() const {
                return js_list;
            };
            const std::vector<std::shared_ptr<Joystick>>& GetVJSList() const {
                return vjs_list;
            };

            std::vector<std::shared_ptr<Joystick>>& GetJSList() {
                return js_list;
            };
            std::vector<std::shared_ptr<Joystick>>& GetVJSList() {
                return vjs_list;
            };

            bool HasFOwnerCapability();

            void Stop() { stopping = true; };

            void CreateInitialJSList();

            std::string GetVersionString() {
                std::string str_version;

                str_version += std::to_string(version[0]);
                str_version += ".";
                str_version += std::to_string(version[1]);
                str_version += ".";
                str_version += std::to_string(version[2]);

                return str_version;
            };

        public:
            const int version[3] = {
                config::major,
                config::minor,
                config::patch
            };
            const int config_version[2] = {
                config::config_major,
                config::config_minor,
            };
            bool stopping = false;

        private:
            SDL_Window* window;
            SDL_GLContext gl_context;

            std::vector<std::shared_ptr<Joystick>> js_list;
            std::vector<std::shared_ptr<Joystick>> vjs_list;
    };
}

#endif // CONTEXT_HPP
