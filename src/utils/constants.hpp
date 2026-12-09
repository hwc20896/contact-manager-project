///  @file constants.hpp
#pragma once

#include <regex>
#include <string_view>

#include "macros.hpp"

namespace Constants {
    namespace Regex {
        /**
         * Regular expression for a valid email address.\n
         * Example: @code tom@qq.com@endcode
         */
        inline const std::regex ValidEmail(R"re(^[A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,}$)re");
    }

    namespace FieldCount {
        GLOBAL_VAR Required = 3uz;
        GLOBAL_VAR Maximum = 6uz;
    }

    GLOBAL_VAR ValidContactSize = 1'000;

    /**
     * @brief ANSI escape codes.
     * @see <a href="https://en.wikipedia.org/wiki/ANSI_escape_code#Control_Sequence_Introducer_commands">ANSI escape code</a>
     */
    namespace ANSIEscapes {
        GLOBAL_STRING Reset = "\033[0m";

        GLOBAL_STRING ColorRed = "\033[31m";
        GLOBAL_STRING ColorGreen = "\033[32m";
        GLOBAL_STRING ColorYellow = "\033[33m";
        GLOBAL_STRING ColorBlue = "\033[34m";
        GLOBAL_STRING ColorMagenta = "\033[35m";
        GLOBAL_STRING ColorCyan = "\033[36m";
        GLOBAL_STRING ColorLightGray = "\033[37m";

        GLOBAL_STRING CleanScreen = "\033[H\033[J";

        GLOBAL_STRING Italic = "\033[3m";
        GLOBAL_STRING Bold = "\033[1m";

        GLOBAL_STRING ShowCursor = "\033[?25h";
        GLOBAL_STRING HideCursor = "\033[?25l";
        GLOBAL_STRING StartAltScreenBuffer = "\033[?1049h";
        GLOBAL_STRING RestoreAltScreenBuffer = "\033[?1049l";

        GLOBAL_STRING ClearLine = "\033[K";
    }

    enum class Menu {
        None,
        Option,
        Insert,
        List,
        Detail,
    };

    GLOBAL_ARRAY MenuText = {
        "Option",
        "Insert",
        "List",
        "Detail",
    };
}
