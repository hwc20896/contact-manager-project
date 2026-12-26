/**
 *  @file dialogs.hpp
 *  @brief Contains dialog templates and global strings used in the program.
 */

#pragma once

#include <algorithm>
#include <format>
#include <string>
#include <string_view>

#include "utils/text.hpp"

namespace DialogTemplate {
    /**
     * @brief Common styling template.
     */
    inline constexpr std::string_view CommonStylingTemplate = "{}{}{}";

    /**
     * @brief Common alert template. Wrapped in red color.
     */
    inline constexpr std::string_view CommonAlertTemplate = "<31>{}</>";

    /**
     * @brief Width of the dialog box.
     */
    inline constexpr int BoxWidth = 70;

    /**
     * @brief Repeats a string `times` times.
     * @param unit The string to repeat.
     * @param times The number of times to repeat.
     * @return std::string The repeated string.
     */
    inline std::string repeat(const std::string_view unit, const int times) {
        std::string out;
        out.reserve(unit.size() * times);
        for (int i = 0; i < times; ++i) {
            out += unit;
        }
        return out;
    }

    /**
     * @brief Creates a line for the dialog box.
     * @param plain The plain text to pad.
     * @param styled The styled text to display.
     * @return `std::string` The formatted line.
     */
    inline std::string boxLine(const std::string_view plain, const std::string_view styled) {
        const int pad = std::max(0, BoxWidth - Text::displayWidth(plain));
        return std::format("│ {}{} │", styled, std::string(pad, ' '));
    }

    /**
     * @brief Creates the top line of the dialog box.
     * @return `std::string` The top line.
     */
    inline std::string boxTop() {
        return std::format("╭{}╮", repeat("─", BoxWidth + 2));
    }

    /**
     * @brief Creates the bottom line of the dialog box.
     * @return `std::string` The bottom line.
     */
    inline std::string boxBottom() {
        return std::format("╰{}╯", repeat("─", BoxWidth + 2));
    }
}

