#include "imgui.h"
#include "SDL3/SDL_init.h"
#include "SDL3/SDL_video.h"
#include <SDL3/SDL_opengl.h>
#include <algorithm>
#include <iostream>
#include <string>

#include "../include/ui.hpp"
#include "../include/json.hpp"
#include "../include/evdev_joystick.hpp"

int make_window(SDL_Window*& window, SDL_GLContext& gl_context) {
    const char* glsl_version = "#version 130";
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
 
    SDL_WindowFlags window_flags = SDL_WINDOW_OPENGL | SDL_WINDOW_BORDERLESS | SDL_WINDOW_RESIZABLE;
    window = SDL_CreateWindow("Joystick Monitor", 1902, 1080, window_flags);
    if (!window) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << std::endl;
        return -1;
    }
 
    // TODO: Check errors
    gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(0);
    
    return 0;
}

int init_imgui(HandsOn::Context& context) {
    SDL_Window* window;
    SDL_GLContext gl_context;
    if (make_window(window, gl_context) != 0) {
        return -1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    ImGui::StyleColorsDark();

    ImGui_ImplSDL3_InitForOpenGL(window, gl_context);
    if (!ImGui_ImplOpenGL3_Init()) {
        std::cerr << "OpenGL3 Initialization failed." << std::endl;
        return -1;
    }

    context.SetGLContext(gl_context);
    context.SetWindow(window);

    return 0;
}

void imgui_frame_init() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
}

void imgui_frame_end(HandsOn::Context& context) {
    static ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);
    glClearColor(clear_color.x * clear_color.w, clear_color.y * clear_color.w, clear_color.z * clear_color.w, clear_color.w);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow(context.GetWindow());
}

// TODO: Refactor this. PLEASE, treat inputs in a single loop
void left_panel(
        HandsOn::Context& context,
        HandsOn::UIContext& ui_context,
        HandsOn::Joystick& joystick) {
    ImGui::BeginChild("Input list",
            ImVec2(ImGui::GetContentRegionAvail().x * 0.2f,
                ImGui::GetContentRegionAvail().y), ImGuiChildFlags_Borders);

    float raw_value = 0;
    std::string button_name = "N/A";
    static ImGuiTreeNodeFlags base_flags = ImGuiTreeNodeFlags_DrawLinesFull;
    if (ImGui::TreeNodeEx("Axes", base_flags)) {
        int display_id = 1;
        for (auto& axis_input : joystick.GetInputs()[HO_AXIS]) {
            int push_count = 0;
            bool active = false;
            auto* input_ptr = &axis_input.second;

            raw_value = input_ptr->GetRawValue();
            if (ui_context.selected_input == input_ptr) {
                push_count++;
                ImGui::PushStyleColor(ImGuiCol_Button,
                        ImGui::GetStyle().Colors[ImGuiCol_ButtonHovered]);
            }

            float neutral_value = (input_ptr->GetAbsMaximumValue() - input_ptr->GetAbsMinimumValue()) / 2;
            // 5% dead zone
            float dead_zone = (input_ptr->GetAbsMaximumValue() - input_ptr->GetAbsMinimumValue()) * 0.05;
            if ((raw_value > neutral_value + dead_zone
                        || raw_value < neutral_value - dead_zone) && ui_context.listening) {
                ImGui::PushStyleColor(ImGuiCol_Button, (ImVec4)ImColor::HSV(0.33f, 1.0f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4)ImColor::HSV(0.0f, 0.0f, 0.1f));
                push_count += 2;
                active = true;
                ui_context.selected_input = input_ptr;
            }

            button_name = "Axis " + std::to_string(display_id);
            if (ImGui::Button(button_name.c_str()))
                ui_context.selected_input = input_ptr;
            ImGui::PopStyleColor(push_count);
            display_id++;
        }
        ImGui::TreePop();
    }
    if (ImGui::TreeNodeEx("Buttons", base_flags)) {
        int display_id = 1;
        for (auto& button_input : joystick.GetInputs()[HO_BUTTON]) {
            int push_count = 0;
            auto* input_ptr = &button_input.second;
            bool active = false;

            raw_value = input_ptr->GetRawValue();
            if (ui_context.selected_input == input_ptr) {
                push_count++;
                ImGui::PushStyleColor(ImGuiCol_Button,
                        ImGui::GetStyle().Colors[ImGuiCol_ButtonHovered]);
            }
            if (raw_value == 1 && ui_context.listening) {
                ImGui::PushStyleColor(ImGuiCol_Button, (ImVec4)ImColor::HSV(0.33f, 1.0f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4)ImColor::HSV(0.0f, 0.0f, 0.1f));
                push_count += 2;
                active = true;
                ui_context.selected_input = input_ptr;
            }

            button_name = "Button " + std::to_string(display_id);
            if (ImGui::Button(button_name.c_str()))
                ui_context.selected_input = input_ptr;
            ImGui::PopStyleColor(push_count);
            display_id++;
        }
        ImGui::TreePop();
    }

    ImGui::EndChild();
}

void input_configuration(
        HandsOn::Context& context,
        HandsOn::UIContext& ui_context) {
    auto* selected_input = ui_context.selected_input;

    if (!selected_input)
        return;

    int item_selected_idx_input = 0;

    bool is_axis = selected_input->GetType() == HO_AXIS;

    ImGui::BeginChild("Input config");
    ImGui::PushFont(NULL, 24.0f);
    ImGui::Text("Input config");
    ImGui::PopFont();
    ImGui::Text("Raw input value: %.2f", selected_input->GetRawValue());
    ImGui::Text("Processed input value: %.2f", selected_input->GetValue());

    auto& vjs_list = context.GetVJSList();

    std::vector<std::string> name_list;
    name_list.push_back("None");
    for (auto& vjs : vjs_list)
        name_list.push_back(vjs->GetName());
    int selected_vjs_id = 0;

    if (selected_input != nullptr && (*selected_input)()) {
        auto it = std::find_if(vjs_list.begin(), vjs_list.end(), [&](const auto& vjs_item) {
                return selected_input->GetDestinationJoystick()->GetName() == vjs_item->GetName();
                });

        if (it != vjs_list.end()) 
            selected_vjs_id = std::distance(vjs_list.begin(), it) + 1;
    }

    std::string combo_preview_value = name_list[selected_vjs_id];

    if (ImGui::BeginCombo("Target virtual joystick", combo_preview_value.c_str())) {
        for (int n = 0; n < name_list.size(); n++) {
            const bool is_selected = (selected_vjs_id == n);
            if (ImGui::Selectable(name_list[n].c_str(), is_selected)) {
                selected_vjs_id = n;
                item_selected_idx_input = 0;
                selected_input->SetDestinationJoystick(selected_vjs_id ?
                    vjs_list[selected_vjs_id - 1] : nullptr);
                selected_input->SetDestinationInput(-1);
                selected_input->SetDestinationType(-1);
            }
        }
        ImGui::EndCombo();
    }

    if (selected_input != nullptr && (*selected_input)()) {
        int n_axes = selected_input->GetDestinationJoystick()->GetAxesCount();
        int n_buttons = selected_input->GetDestinationJoystick()->GetButtonsCount();
        int input_count = n_axes + n_buttons;

        bool is_selected_input_axis = selected_input->GetDestinationType() == HO_AXIS 
            || selected_input->GetDestinationType() == -1;
        int selected_destination = selected_input->GetDestinationInput();
        item_selected_idx_input = (is_selected_input_axis ?
                selected_destination + 1 : selected_destination + 1 + n_axes);

        bool is_axis = false;

        name_list.clear();
        name_list.push_back("None");

        std::string name;

        for (int i = 0; i < input_count; i++) {
            is_axis = i < n_axes;
            int name_index = (is_axis) ? i : i - n_axes;
            name = ((is_axis) ? "Axis " : "Button ") + std::to_string(name_index + 1);
            name_list.push_back(name);
        }
        combo_preview_value = name_list[item_selected_idx_input];

        if (ImGui::BeginCombo("Target virtual input", combo_preview_value.c_str())) {
            for (int n = 0; n < name_list.size(); n++) {
                is_axis = n < n_axes;
                const bool is_selected = (item_selected_idx_input == n);
                if (ImGui::Selectable(name_list[n].c_str(), is_selected)) {
                    selected_input->SetDestinationInput(is_axis ? n - 1 : n - 1 - n_axes);
                    selected_input->SetDestinationType(is_axis ? HO_AXIS : HO_BUTTON);
                }
            }

            ImGui::EndCombo();
        }
    }

    ImGui::EndChild();
}

void hardware_joysticks_right_panel(
        HandsOn::Context& context,
        HandsOn::UIContext& ui_context,
        HandsOn::EvJoystick& joystick) {
    static bool hide_steam_warning = false;
    ImGui::BeginChild("Joystick config");
    if (!context.HasFOwnerCapability()) {
        ImGui::BeginDisabled();
    }
    if (joystick.IsLocked()) {
        if (ImGui::Button("Un-hide joystick"))
            joystick.Unlock();
    } else {
        if (ImGui::Button("Hide joystick")) {
            if (!hide_steam_warning)
                ImGui::OpenPopup("Game/Steam restart warning");
            joystick.Lock();
        }
    }
    if (!context.HasFOwnerCapability()) {
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));
        ImGui::TextWrapped("This program currently doesn't have permission required to hide devices");
        ImGui::PopStyleColor();
    }

    if (ImGui::BeginPopupModal("Game/Steam restart warning", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Hiding/Un-hiding a joystick from steam or a game requires the game/steam to be restarted for changes to take effect.");
        ImGui::Separator();
        ImGui::Checkbox("Don't remind me again this launch.", &hide_steam_warning);
        if (ImGui::Button("Understood", ImVec2(120, 0)))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    ImGui::Separator();

    input_configuration(context, ui_context);

    ImGui::EndChild();
}

void virtual_joysticks_right_panel(
        HandsOn::Context& context, HandsOn::UIContext& ui_context,
        HandsOn::VJoystick& vjs) {
    ImGui::BeginChild("Virtual Joystick config");

    int axis_count = vjs.GetAxesCount();
    int button_count = vjs.GetButtonsCount();
    ImGui::InputInt("Axis count", &axis_count);
    ImGui::InputInt("Button count", &button_count);
    vjs.SetAxisCount(axis_count);
    vjs.SetButtonCount(button_count);

    ImGui::Text("%s", vjs.GetName().c_str());
    ImGui::EndChild();
}

void hardware_joystick_ui_content(
        HandsOn::Context& context,
        HandsOn::UIContext& ui_context,
        HandsOn::Joystick& joystick) {
    HandsOn::EvJoystick* js = (HandsOn::EvJoystick*)&joystick;

    left_panel(context, ui_context, *js);

    ImGui::SameLine();

    hardware_joysticks_right_panel(context, ui_context, *js);
}

/* TODO: doubleclicking the tab renames the vjoy? or should it be a 
 * field? name cannot be empty or none
 */
void joystick_tab_list(HandsOn::Context& context, HandsOn::UIContext& ui_context) {
    int item_selected_idx = 0;
    auto& js_list = context.GetJSList();
    auto& vjs_list = context.GetVJSList();

    if (ImGui::BeginTabBar("JoystickList")) {
        for (auto js : js_list) {
            if (ImGui::BeginTabItem(js->GetName().c_str())) {
                hardware_joystick_ui_content(context, ui_context, *js.get());
                ImGui::EndTabItem();
            }
        }

        for (int i = 0; i < vjs_list.size(); i++) {
            auto vjs = vjs_list[i];
            bool opened = true;
            bool result = ImGui::BeginTabItem(vjs->GetName().c_str(), &opened);
            if (!opened)
                context.MarkVJoystickForDeletion(i);
            if (result) {
                virtual_joysticks_right_panel(context, ui_context, (HandsOn::VJoystick&)*vjs);
                ImGui::EndTabItem();
            }
        }

        if (ImGui::TabItemButton("+")) {
            int vjs_count = context.VJSCount();
            std::string vjoystick_name = "HandsOn Virtual joystick: " + std::to_string(vjs_count);

            vjs_list.push_back(std::move(std::make_shared<HandsOn::VJoystick>
                        (vjoystick_name, 4, 4, vjs_count)));
            if (((HandsOn::VJoystick*)vjs_list[vjs_count].get())->Initialize() != 0)
                throw std::runtime_error("Couldn't create virtual Joystick.");
        }

        ImGui::EndTabBar();
    }
}

void imgui_loop(HandsOn::Context& context, HandsOn::UIContext& ui_context) {
    static bool popup_closed = false;
    ImGuiIO io;

    io = ImGui::GetIO();

    imgui_frame_init();

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
#ifdef IMGUI_HAS_VIEWPORT
    ImGui::SetNextWindowViewport(viewport->ID);
#endif

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration
        | ImGuiWindowFlags_NoMove
        | ImGuiWindowFlags_NoResize
        | ImGuiWindowFlags_NoSavedSettings
        | ImGuiWindowFlags_NoBringToFrontOnFocus
        | ImGuiWindowFlags_NoTitleBar
        | ImGuiWindowFlags_NoCollapse;


    if (ImGui::Begin("HandsOn", nullptr, flags)) {
        bool listen_pressed = false;
        std::string listen_button_name = "Listen to inputs";
        if (ui_context.listening) {
            ImGui::PushStyleColor(ImGuiCol_Button,
                    ImGui::GetStyle().Colors[ImGuiCol_ButtonActive]);
            listen_button_name = "Listening to inputs...";
        }
        if (ImGui::Button(listen_button_name.c_str())) {
            ui_context.listening = !ui_context.listening;
            listen_pressed = true;
        }
        if (!listen_pressed && ui_context.listening
                || listen_pressed && !ui_context.listening)
            ImGui::PopStyleColor();

        ImGui::SameLine();

        ImGui::Text("%s", context.GetVersionString().c_str());

        ImGui::SameLine();

        float button_width = 180;
        ImGui::SetCursorPosX(ImGui::GetWindowContentRegionMax().x - button_width);

        if (ImGui::Button("Load config"))
            HandsOn::load_config(context);

        ImGui::SameLine();

        if (ImGui::Button("Save config"))
            HandsOn::write_config(context);

        joystick_tab_list(context, ui_context);

        ImGui::End();
    }

    imgui_frame_end(context);
}
