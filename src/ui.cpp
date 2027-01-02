#include "SDL3/SDL_dialog.h"
#include "context.hpp"
#include "imgui.h"
#include "SDL3/SDL_init.h"
#include "SDL3/SDL_video.h"
#include <SDL3/SDL_opengl.h>
#include <algorithm>
#include <iostream>
#include <string>
#include <mutex>
#include <atomic>
#include <thread>
#include <nfd.hpp>
#include <nfd_sdl3.h>

#include "../include/ui.hpp"
#include "../include/json.hpp"
#include "../include/evdev_joystick.hpp"
#include "input.hpp"
#include "nfd.h"

enum class FilePickerAction  { None, SaveConfig, LoadConfig };

struct FilePickerState {
    std::mutex mutex;
    std::atomic<bool> is_open;
    FilePickerAction action = FilePickerAction::None;
    std::string path;
};

FilePickerState g_file_picker_state;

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

void imgui_style() {
    /*
     * Credit for the style goes to
     * https://github.com/Advik-B
     * https://github.com/ocornut/imgui/issues/707#issuecomment-4995755614
    */
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;

    // Backgrounds 
    colors[ImGuiCol_WindowBg]           = ImVec4(0.12f, 0.13f, 0.15f, 1.00f); // Dark grey base
    colors[ImGuiCol_ChildBg]            = ImVec4(0.14f, 0.15f, 0.17f, 1.00f);
    colors[ImGuiCol_PopupBg]            = ImVec4(0.10f, 0.10f, 0.12f, 0.95f);
    colors[ImGuiCol_Border]             = ImVec4(0.30f, 0.33f, 0.42f, 0.40f);

    //Text 
    colors[ImGuiCol_Text]               = ImVec4(0.90f, 0.93f, 0.95f, 1.00f);
    colors[ImGuiCol_TextDisabled]       = ImVec4(0.60f, 0.65f, 0.70f, 1.00f);

    // Headers 
    colors[ImGuiCol_Header]             = ImVec4(0.36f, 0.42f, 0.55f, 0.60f);
    colors[ImGuiCol_HeaderHovered]      = ImVec4(0.44f, 0.50f, 0.68f, 0.80f);
    colors[ImGuiCol_HeaderActive]       = ImVec4(0.46f, 0.55f, 0.75f, 1.00f);

    // Buttons 
    colors[ImGuiCol_Button]             = ImVec4(0.28f, 0.34f, 0.48f, 0.70f);
    colors[ImGuiCol_ButtonHovered]      = ImVec4(0.36f, 0.45f, 0.65f, 0.85f);
    colors[ImGuiCol_ButtonActive]       = ImVec4(0.40f, 0.50f, 0.70f, 1.00f);

    // Frames 
    colors[ImGuiCol_FrameBg]            = ImVec4(0.20f, 0.22f, 0.28f, 1.00f);
    colors[ImGuiCol_FrameBgHovered]     = ImVec4(0.28f, 0.32f, 0.42f, 1.00f);
    colors[ImGuiCol_FrameBgActive]      = ImVec4(0.32f, 0.38f, 0.50f, 1.00f);

    // Tabs 
    colors[ImGuiCol_Tab]                = ImVec4(0.26f, 0.30f, 0.42f, 0.80f);
    colors[ImGuiCol_TabHovered]         = ImVec4(0.36f, 0.42f, 0.58f, 1.00f);
    colors[ImGuiCol_TabActive]          = ImVec4(0.42f, 0.50f, 0.68f, 1.00f);
    colors[ImGuiCol_TabUnfocused]       = ImVec4(0.20f, 0.24f, 0.32f, 0.80f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.30f, 0.36f, 0.50f, 1.00f);

    // Titles 
    colors[ImGuiCol_TitleBg]            = ImVec4(0.20f, 0.25f, 0.30f, 1.00f);
    colors[ImGuiCol_TitleBgActive]      = ImVec4(0.25f, 0.30f, 0.40f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed]   = ImVec4(0.10f, 0.12f, 0.15f, 0.75f);

    // Scrollbars 
    colors[ImGuiCol_ScrollbarBg]        = ImVec4(0.13f, 0.14f, 0.18f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab]      = ImVec4(0.25f, 0.30f, 0.38f, 0.60f);
    colors[ImGuiCol_ScrollbarGrabHovered]=ImVec4(0.35f, 0.40f, 0.50f, 0.80f);
    colors[ImGuiCol_ScrollbarGrabActive]= ImVec4(0.45f, 0.50f, 0.65f, 1.00f);

    // Checkboxes / Radios 
    colors[ImGuiCol_CheckMark]          = ImVec4(0.80f, 0.85f, 1.00f, 1.00f);

    // Sliders 
    colors[ImGuiCol_SliderGrab]         = ImVec4(0.50f, 0.65f, 0.90f, 1.00f);
    colors[ImGuiCol_SliderGrabActive]   = ImVec4(0.60f, 0.75f, 1.00f, 1.00f);

    // Resize Grip 
    colors[ImGuiCol_ResizeGrip]         = ImVec4(0.30f, 0.40f, 0.50f, 0.60f);
    colors[ImGuiCol_ResizeGripHovered]  = ImVec4(0.40f, 0.50f, 0.60f, 0.80f);
    colors[ImGuiCol_ResizeGripActive]   = ImVec4(0.50f, 0.60f, 0.80f, 1.00f);

    // Separator 
    colors[ImGuiCol_Separator]          = ImVec4(0.35f, 0.40f, 0.48f, 0.7f);
    colors[ImGuiCol_SeparatorHovered]   = ImVec4(0.50f, 0.60f, 0.72f, 0.9f);
    colors[ImGuiCol_SeparatorActive]    = ImVec4(0.65f, 0.70f, 0.85f, 1.0f);

    // Menus and Tooltips 
    colors[ImGuiCol_MenuBarBg]          = ImVec4(0.14f, 0.15f, 0.17f, 1.00f);
    // colors[ImGuiCol_TooltipBg]          = ImVec4(0.18f, 0.20f, 0.25f, 0.95f);

    // Drag & Drop 
    colors[ImGuiCol_DragDropTarget]     = ImVec4(0.50f, 0.85f, 1.00f, 0.90f);

    // Style Metrics 
    //style.WindowRounding    = 8.0f;
    style.ChildRounding     = 6.0f;
    style.FrameRounding     = 5.0f;
    style.PopupRounding     = 6.0f;
    style.ScrollbarRounding = 5.0f;
    style.GrabRounding      = 4.0f;
    style.TabRounding       = 5.0f;

    style.WindowBorderSize  = 0.0f;
    style.FrameBorderSize   = 0.0f;
    style.PopupBorderSize   = 1.0f;

    style.WindowPadding     = ImVec2(16, 16);
    //style.ItemSpacing       = ImVec2(10, 10);
    style.ItemInnerSpacing  = ImVec2(6, 4);
    style.IndentSpacing     = 20.0f;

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

    imgui_style();

    context.SetGLContext(gl_context);
    context.SetWindow(window);

    if (NFD_Init() != NFD_OKAY)
        std::cout << "NFD_Init Error: " << NFD_GetError() << std::endl;
    NFD_SetDisplayPropertiesFromSDL();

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
            ImVec2(ImGui::GetContentRegionAvail().x * 0.1f,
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

    ImGui::BeginGroup();
    ImGui::PushFont(NULL, 24.0f);
    ImGui::Text("Input config");
    ImGui::PopFont();
    if (selected_input->GetType() == HO_AXIS) {
        float min_value = selected_input->GetAbsMinimumValue();
        float max_value = selected_input->GetAbsMaximumValue();
        float mapped_value = 0 + (selected_input->GetRawValue() - min_value) * (1 - 0) / (max_value - min_value);
        ImGui::ProgressBar(mapped_value, ImVec2(200.0f, 0.0f), nullptr);
    }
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

    ImGui::EndGroup();
}

void hardware_joysticks_right_panel(
        HandsOn::Context& context,
        HandsOn::UIContext& ui_context,
        HandsOn::EvJoystick& joystick) {
    static bool hide_steam_warning = false;
    ImGui::BeginGroup();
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

    ImGui::EndGroup();
}

void virtual_joysticks_content(
        HandsOn::Context& context, HandsOn::UIContext& ui_context,
        HandsOn::VJoystick& vjs) {
    ImGui::BeginGroup();

    int axis_count = vjs.GetAxesCount();
    int button_count = vjs.GetButtonsCount();
    ImGui::InputInt("Axis count", &axis_count);
    ImGui::InputInt("Button count", &button_count);
    vjs.SetAxisCount(axis_count);
    vjs.SetButtonCount(button_count);

    ImGui::Text("%s", vjs.GetName().c_str());

    for (auto& input_pair : vjs.GetInputs()[HO_AXIS]) {
        auto& input = input_pair.second;
        float min_value = input.GetAbsMinimumValue();
        float max_value = input.GetAbsMaximumValue();
        float mapped_value = 0 + (input.GetRawValue() - min_value) * (1 - 0) / (max_value - min_value);
        ImGui::ProgressBar(mapped_value, ImVec2(200.0f, 0.0f), nullptr);
        ImGui::SameLine();
        ImGui::Text("%i", input_pair.first);
    }

    ImGui::EndGroup();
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

void hardware_joystick_tab(HandsOn::Context& context, HandsOn::UIContext& ui_context) {
    auto& js_list = context.GetJSList();

    if (js_list.empty()) {
        ImGui::Text("No device detected.");
        return;
    }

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
    ImGui::SetItemTooltip("When in listening mode, axes and buttons being interacted with will light up green.");
    if (!listen_pressed && ui_context.listening
            || listen_pressed && !ui_context.listening)
        ImGui::PopStyleColor();

    if (ImGui::BeginTabBar("hardware_joystick_list")) {
        for (auto js : js_list) {
            if (ImGui::BeginTabItem(js->GetName().c_str())) {
                hardware_joystick_ui_content(context, ui_context, *js.get());
                ImGui::EndTabItem();
            }
        }

        ImGui::EndTabBar();
    }
}

/* TODO: doubleclicking the tab renames the vjoy? or should it be a 
 * field? name cannot be empty or none
 */
void virtual_joystick_tab(HandsOn::Context& context, HandsOn::UIContext& ui_context) {
    auto& vjs_list = context.GetVJSList();

    if (ImGui::BeginTabBar("virtual_joystick_list")) {
        for (int i = 0; i < vjs_list.size(); i++) {
            auto vjs = vjs_list[i];
            bool opened = true;
            bool result = ImGui::BeginTabItem(vjs->GetName().c_str(), &opened);
            if (!opened)
                context.MarkVJoystickForDeletion(i);
            if (result) {
                virtual_joysticks_content(context, ui_context, (HandsOn::VJoystick&)*vjs);
                ImGui::EndTabItem();
            }
        }

        std::string create_joystick_value = vjs_list.empty()? "Create virtual joystick" : "+";
        if (ImGui::TabItemButton(create_joystick_value.c_str())) {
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

void joystick_type_tab_bar(HandsOn::Context& context, HandsOn::UIContext& ui_context) {
    if (ImGui::BeginTabBar("joystick_tab_types")) {
        if (ImGui::BeginTabItem("Hardware Joystick")) {
            hardware_joystick_tab(context, ui_context);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Virtual Joystick")) {
            virtual_joystick_tab(context, ui_context);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

void run_file_dialog(nfdwindowhandle_t parentWindow, FilePickerAction action) {
    nfdu8char_t* path_buff = nullptr;
    nfdu8filteritem_t config_filters[1] = { { "Config file", "json" } };
    nfdresult_t result = NFD_CANCEL;

    if (action == FilePickerAction::SaveConfig) {
        nfdsavedialogu8args_t args = {0};
        args.parentWindow = parentWindow;
        args.filterList = config_filters;
        args.filterCount = 1;
        args.defaultName = "config.json";
        result = NFD_SaveDialogU8_With(&path_buff, &args);
    } else if (action == FilePickerAction::LoadConfig) {
        nfdopendialogu8args_t args = {0};
        args.parentWindow = parentWindow;
        args.filterList = config_filters;
        args.filterCount = 1;
        result = NFD_OpenDialogU8_With(&path_buff, &args);
    }

    if (result == NFD_OKAY && path_buff != nullptr) {
        {
            std::lock_guard<std::mutex> lock(g_file_picker_state.mutex);
            g_file_picker_state.path = path_buff;
            g_file_picker_state.action = action;
        }
        NFD_FreePathU8(path_buff);
    }

    g_file_picker_state.is_open = false;
}

void trigger_dialog(SDL_Window* window, FilePickerAction action) {
    if (g_file_picker_state.is_open)
        return;
    g_file_picker_state.is_open = true;

    nfdwindowhandle_t parentWindow = {};
    NFD_GetNativeWindowFromSDLWindow(window, &parentWindow);

    std::thread(run_file_dialog, parentWindow, action).detach();
}

void main_menu_bar(HandsOn::Context& context, HandsOn::UIContext& ui_context) {
    static bool open_version_popup = false;

    {
        std::lock_guard<std::mutex> lock(g_file_picker_state.mutex);
        if (g_file_picker_state.action != FilePickerAction::None) {
            if (g_file_picker_state.action == FilePickerAction::SaveConfig) {
                HandsOn::write_config(g_file_picker_state.path.c_str(), context);
            } else if (g_file_picker_state.action == FilePickerAction::LoadConfig) {
                HandsOn::load_config(g_file_picker_state.path.c_str(), context);
            }
            g_file_picker_state.action = FilePickerAction::None;
            g_file_picker_state.path.clear();
        }
    }

    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            ImGui::BeginDisabled(g_file_picker_state.is_open);
            if (ImGui::MenuItem("Save config"))
                trigger_dialog(context.GetWindow(), FilePickerAction::SaveConfig);
            if (ImGui::MenuItem("Load config"))
                trigger_dialog(context.GetWindow(), FilePickerAction::SaveConfig);

            ImGui::EndDisabled();

            ImGui::Separator();
            if (ImGui::MenuItem("Quit"))
                context.Stop();
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("About")) {
            if (ImGui::MenuItem("Version"))
                open_version_popup = true;

            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }

    if (open_version_popup)
        ImGui::OpenPopup("Version");

    if (ImGui::BeginPopupModal("Version", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Alpha %s", context.GetVersionString().c_str());
        open_version_popup = false;
        ImGui::EndPopup();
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
        main_menu_bar(context, ui_context);

        joystick_type_tab_bar(context, ui_context);
    }
    ImGui::End();

    imgui_frame_end(context);
}
