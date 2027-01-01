#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include "../include/json.hpp"
#include "../include/evdev_joystick.hpp"

using nlohmann::json;

void HandsOn::load_config(const std::string& file, HandsOn::Context& context) {
    auto& js_list = context.GetJSList();
    context.ClearVJoysticks();
    auto& vjs_list = context.GetVJSList();
    std::ifstream input_file(file);
    if (!input_file)
        throw std::runtime_error("Couldn't open config.json.");
    json data = json::parse(input_file);
    if (data.empty())
        throw std::runtime_error("Error parsing config.json.");

    int json_config_version[2];
    if (data.contains("config_version")) {
        json_config_version[0] = data["config_version"][0].get<int>();
        json_config_version[1] = data["config_version"][1].get<int>();
    } else
        throw std::runtime_error("Error, config file missing config_version field.");

    if (json_config_version[0] != context.config_version[0])
        throw std::runtime_error("Error, config file is incompatible.");

    for (auto& json_vjoystick : data["virtual_joysticks"]) {
        vjs_list.push_back(std::move(std::make_shared<HandsOn::VJoystick>(
                        json_vjoystick["name"].get<std::string>(),
                        json_vjoystick["naxes"].get<int>(),
                        json_vjoystick["nbuttons"].get<int>(),
                        json_vjoystick["vid"].get<int>())));
        if (((HandsOn::VJoystick*)
                    vjs_list[json_vjoystick["vid"].get<int>()]
                    .get())->Initialize() != 0)
            throw std::runtime_error("Couldn't create virtual Joystick.");
    }

    for (auto& json_joystick : data["hardware_joysticks"]) {
        for (auto& joystick : js_list) {
            auto ev_joystick = (HandsOn::EvJoystick*)joystick.get();
            std::string guid = ev_joystick->GetUniq();

            if (guid == json_joystick["guid"].get<std::string>()) {
                for (auto& json_input : json_joystick["inputs"]) {
                    short type = json_input["type"].get<short>();
                    auto& input = ev_joystick->GetInput(type, json_input["id"].get<int>());
                    input.SetDestinationInput(json_input["dest_input"].get<int>());
                    input.SetDestinationType(json_input["dest_type"].get<int>());
                    input.SetType(type);

                    auto comp = [&](std::shared_ptr<HandsOn::Joystick> c_joystick) {
                        return c_joystick->GetName() == json_input["vjs_dest"];
                    };

                    auto it = std::find_if(vjs_list.begin(),
                            vjs_list.end(), comp);

                    std::shared_ptr<HandsOn::Joystick> selected = nullptr;
                    if (it != vjs_list.end())
                        selected = *it.base();
                    // TODO: Use VID instead of name
                    input.SetDestinationJoystick((json_input["vjs_dest"] == "none" ?
                            nullptr : selected));
                }
            }
        }
    }

    input_file.close();
}

// TODO: vjs_dest should be vid rather than name probably.
nlohmann::json write_inputs(HandsOn::EvJoystick& joystick) {
    nlohmann::json inputs;

    for (const auto& input_map : joystick.GetInputs()) {
        for (const auto& input_tupple : input_map.second) {
            const auto& input = input_tupple.second;
            nlohmann::json json_inputs;
            json_inputs["id"] = input_tupple.first;
            json_inputs["type"] = input_map.first;
            json_inputs["dest_type"] = input.GetDestinationType();
            json_inputs["dest_input"] = input.GetDestinationInput();
            json_inputs["vjs_dest"] =
                (input() ? input.GetDestinationJoystick()->GetName() : "none");
            inputs.push_back(json_inputs); 
        }
    }

    return inputs;
};

void HandsOn::write_config(const std::string& file, HandsOn::Context& context) {
    std::ofstream output_file(file);
    if (!output_file)
        throw std::runtime_error("Couldn't create/open config.json.");

    nlohmann::json config;
    config["config_version"] = context.config_version;

    const auto& js_list = context.GetJSList();
    const auto& vjs_list = context.GetVJSList();

    for (const auto& joystick : js_list) {
        auto ev_joystick =
            (HandsOn::EvJoystick*)joystick.get();

        nlohmann::json json_joystick;

        json_joystick["inputs"] = write_inputs(*ev_joystick);
        json_joystick["guid"] = ev_joystick->GetUniq(); 
        json_joystick["name"] = ev_joystick->GetName();

        config["hardware_joysticks"].push_back(json_joystick);
    }

    for (const auto& joystick : vjs_list) {
        auto v_joystick =
            (HandsOn::VJoystick*)joystick.get();

        nlohmann::json json_joystick;

        json_joystick["nbuttons"] = v_joystick->GetButtonsCount();
        json_joystick["naxes"] = v_joystick->GetAxesCount();
        json_joystick["vid"] = v_joystick->GetVID();
        json_joystick["name"] = v_joystick->GetName();

        config["virtual_joysticks"].push_back(json_joystick);
    }

    output_file << config.dump(4) << std::endl;
    output_file.close();
}
