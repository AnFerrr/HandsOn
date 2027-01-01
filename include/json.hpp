#ifndef JSON_HPP
#define JSON_HPP

#include "context.hpp"

namespace HandsOn {
    void load_config(const std::string& file, HandsOn::Context& context);
    void write_config(const std::string& file, HandsOn::Context& context);
}

#endif // JSON_HPP
