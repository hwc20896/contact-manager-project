#pragma once

#include <string_view>
#include <optional>

#include "utils/constants.hpp"

namespace Pages {
    struct NavRequest {
        //  std::nullopt -> exit program
        std::optional<Constants::Menu> target;
        std::string_view message;
        std::string_view color;

        explicit NavRequest(const std::optional<Constants::Menu> target, const std::string_view message = "", const std::string_view color = "")
            : target(target), message(message), color(color) {}
    };
}
