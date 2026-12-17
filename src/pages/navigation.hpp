#pragma once

#include <string_view>
#include <optional>

#include "utils/constants.hpp"
#include "utils/macros.hpp"

BEGIN_NAMESPACE(Pages)

struct NavRequest {
    //  std::nullopt -> exit program
    std::optional<Constants::Menu> target;
    std::string_view message;
    std::string_view color;
    int subjectID = 0;

    explicit NavRequest(
        const std::optional<Constants::Menu> _target,
        const std::string_view _message = "",
        const std::string_view _color = "",
        const int _subjectID = 0
    ) : target(_target), message(_message), color(_color), subjectID(_subjectID) {}
};

END_NAMESPACE
