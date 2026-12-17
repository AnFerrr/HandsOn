#include "SDL3/SDL.h"
#include "SDL3/SDL_events.h"
#include "SDL3/SDL_joystick.h"
#include <SDL3/SDL_stdinc.h>
#include <iostream>
#include <libevdev-1.0/libevdev/libevdev-uinput.h>
#include <string>
#include <poll.h>
#include "libevdev-1.0/libevdev/libevdev.h"

#include "../include/ui.hpp"
#include "../include/joystick.hpp"
#include "../include/evdev_joystick.hpp"
#include "../include/context.hpp"
#include "../include/directory_watcher.hpp"

const char* path = "/dev/input";

int sdl_init() {
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (!SDL_Init(SDL_INIT_JOYSTICK | SDL_INIT_VIDEO)) {
        std::cerr << "SDL3 couldn't initialize." << std::endl;
        return 1;
    }

    return 0;
}

int init(HandsOn::Context& context) {
    int res = sdl_init();
    if (res != 0)
        return res;

    res = init_imgui(context);
    if (res != 0)
        return res;

    return res;
}

int main() {
    HandsOn::Context context;
    HandsOn::UIContext ui_context;

    int res = init(context);
    if (res != 0)
        return res;

    int wd = 0;
    auto pfd = HandsOn::initialize_inotify(path, wd);
    if (pfd == std::nullopt)
        return 1;

    context.CreateInitialJSList();

    bool event_present = false;

    do {
        std::unordered_map<std::string, bool> joysticks_events;
        event_present = HandsOn::detect_peripherial_changes(pfd.value());
        if (event_present)
            joysticks_events = HandsOn::filter_js_events(pfd.value());
        for (auto& joystick_event : joysticks_events) {
            if (joystick_event.second) {
                std::shared_ptr<HandsOn::Joystick> ho_joystick =
                    HandsOn::EvJoystick::CreateEvJoystick(joystick_event.first, context);

                if (!ho_joystick)
                    break;

                context.AddJoystick(ho_joystick);
            }
        }

        auto& js_list = context.GetJSList();
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT) {
                context.Stop();
            } else if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
                    event.window.windowID == SDL_GetWindowID(context.GetWindow())) {
                context.Stop();
            }
            /*
            else if (event.type == SDL_EVENT_JOYSTICK_REMOVED) {
                for (int i = 0; i < context.JSCount(); i++) {
                    HandsOn::SDLJoystick* sdl_joystick =
                        (HandsOn::SDLJoystick*)js_list[i].get();
                    if (sdl_joystick->js &&
                            (SDL_GetJoystickID(sdl_joystick->js) == event.gdevice.which)) {
                        // TODO: This should be redundant
                        // SDL_CloseJoystick(sdl_joystick->js);
                        context.RemoveJoystick(i);
                    }
                }
            }
            */
        }
        imgui_loop(context, ui_context);

        for (auto& joystick : js_list) {
            if (!joystick->GetDeletionStatus()) {
                joystick->Update();
                for (auto& input_map : joystick->GetInputs()) {
                    for (auto& input : input_map.second) {
                        // TODO: Redo this
                        input.second.ApplyFilters();
                        if (input.second())
                            input.second.GetDestinationJoystick()->SetInputValue(input.second);
                    }
                }
            }
        }

        auto& vjs_list = context.GetVJSList();
        for (auto& vjs : vjs_list)
            if (!vjs->GetDeletionStatus())
                vjs->Update();

        context.CleanupMarkedJoysticks();
        SDL_Delay(1);
    } while (!context.stopping);

    HandsOn::shutdown_inotify(pfd.value(), wd);

    // TODO: Check errors
    SDL_GL_DestroyContext(context.GetGLContext());
    SDL_Quit();

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    return 0;
}
