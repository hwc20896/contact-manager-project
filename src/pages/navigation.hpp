/**
 * @file navigation.hpp
 * @brief Navigation Page
 */

#pragma once

#include <string_view>
#include <optional>

#include "utils/constants.hpp"

namespace Pages {
    /**
     * @struct NavRequest
     * @brief Navigation Request
     */
    struct NavRequest {
        ///  The target menu.
        std::optional<Constants::Menu> target;

        ///  The message to display.
        std::string_view message;

        ///  The color of the message.
        std::string_view color;

        ///  The subject ID.
        int subjectID = 0;

        /**
         * @brief Construct a new Nav Request object
         *
         * @param _target The target menu, `std::nullopt` to exit program.
         * @param _message The message to display (optional).
         * @param _color The color of the message (optional).
         * @param _subjectID The subject ID (optional).
         */
        explicit NavRequest(
            const std::optional<Constants::Menu> _target,
            const std::string_view _message = "",
            const std::string_view _color = "",
            const int _subjectID = 0
        ) : target(_target), message(_message), color(_color), subjectID(_subjectID) {}
    };
}
