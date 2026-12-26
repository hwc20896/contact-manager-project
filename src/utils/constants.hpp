/**
 *  @file constants.hpp
 *  @brief Contains various constants used throughout the application.
 */
#pragma once

#include <regex>
#include <string_view>
#include <array>

namespace Constants {
    namespace Regex {
        /**
         * @brief Regular expression for a valid email address.\n
         * Example: `tom@qq.com`
         */
        inline const std::regex ValidEmail = std::regex(R"re(^[A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,}$)re");
    }

    namespace FieldCount {
        /**
         * @brief The minimum number of fields required.
         */
        inline constexpr std::size_t Required = 3uz;

        /**
         * @brief The maximum number of fields allowed.
         */
        inline constexpr std::size_t Maximum = 6uz;
    }

    /**
     * @brief The maximum number of valid contacts allowed.
     */
    inline constexpr int ValidContactSize = 1'000;

    /**
     * @brief ANSI escape codes.
     * @see <a href="https://man7.org/linux/man-pages/man4/console_codes.4.html">ANSI escape code</a>
     */
    namespace ANSIEscapes {
        /**
         * @brief Resets the terminal to its default settings.
         */
        inline constexpr std::string_view Reset = "\033[0m";

        /**
         * @brief Sets the text color to red.
         */
        inline constexpr std::string_view ColorRed = "\033[31m";

        /**
         * @brief Sets the text color to green.
         */
        inline constexpr std::string_view ColorGreen = "\033[32m";

        /**
         * @brief Sets the text color to yellow.
         */
        inline constexpr std::string_view ColorYellow = "\033[33m";

        /**
         * @brief Sets the text color to blue.
         */
        inline constexpr std::string_view ColorBlue = "\033[34m";

        /**
         * @brief Sets the text color to cyan.
         */
        inline constexpr std::string_view ColorCyan = "\033[36m";

        /**
         * @brief Sets the text color to light gray.
         */
        inline constexpr std::string_view ColorLightGray = "\033[90m";

        /**
         * @brief Sets the text color to bright magenta.
         */
        inline constexpr std::string_view ColorBrightMagenta = "\033[95m";

        /**
         * @brief Sets the text color to bright cyan.
         */
        inline constexpr std::string_view ColorBrightCyan = "\033[96m";

        /**
         * @brief Clears the screen and moves the cursor to the top-left corner.
         */
        inline constexpr std::string_view CleanScreen = "\033[H\033[J";

        /**
         * @brief Sets the text to bold.
         */
        inline constexpr std::string_view Bold = "\033[1m";

        /**
         * @brief Shows the cursor.
         */
        inline constexpr std::string_view ShowCursor = "\033[?25h";

        /**
         * @brief Hides the cursor.
         */
        inline constexpr std::string_view HideCursor = "\033[?25l";

        /**
         * @brief Starts the alternative screen buffer.
         */
        inline constexpr std::string_view StartAltScreenBuffer = "\033[?1049h";

        /**
         * @brief Restores the alternative screen buffer.
         */
        inline constexpr std::string_view RestoreAltScreenBuffer = "\033[?1049l";

        /**
         * @brief Clears the current line.
         */
        inline constexpr std::string_view ClearLine = "\033[K";
    }

    /**
     * @brief Enumerates the different menus in the application.
     */
    enum class Menu {
        None, ///< No menu
        Insert, ///< Insert menu
        List,   ///< List menu
        Detail, ///< Detail menu
        Edit, ///< Edit menu
    };

    /**
     * @brief Text for each menu option.
     */
    inline constexpr std::array<const char*, 4> MenuText = {
        "Insert",
        "List",
        "Detail",
        "Edit",
    };
}
