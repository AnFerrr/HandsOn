#ifndef CONTEXT_HPP
#define CONTEXT_HPP

#include "../include/joystick.hpp"
#include "SDL3/SDL.h"
#include "SDL3/SDL_joystick.h"
#include <SDL3/SDL_stdinc.h>
#include "../include/vjoystick.hpp"

namespace HandsOn {
    // TODO: Make vj_list and j_list a single list
    class Context {
        public:
            void SetWindow(SDL_Window* window) {
                this->window = window;
            };
            SDL_Window* GetWindow() { return window; };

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

            void SetSudo(bool sudo) {
                static bool is_set = false;
                if (!is_set)
                    this->is_sudo = sudo;
                is_set = true;
            };
            bool GetSudo() {
                return this->is_sudo;
            };

            void Stop() { stopping = true; };

            void CreateInitialJSList();

        private:
            SDL_Window* window;
            SDL_GLContext gl_context;

            std::vector<std::shared_ptr<Joystick>> js_list;
            std::vector<std::shared_ptr<Joystick>> vjs_list;

            bool is_sudo = false;

        public:
            bool stopping = false;
    };
}

#endif // CONTEXT_HPP
