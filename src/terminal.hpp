#pragma once

#include <string_view>
#include <print>
#include "utils/keypress.hpp"

class Terminal final {
    //  Looks more like a static class
    public:
        Terminal();
        ~Terminal();

        //  Note: this will not insert a newline
        void println(const std::string& s);
        void moveTo(int row, int col);
        void clearAll();
        void setCursorVisible(bool visible);

        ///  Returns true if a key is pressed, false if the program is aborted
        [[nodiscard]] static bool waitForKey();
        [[nodiscard]] static Key readKey();

        void bell() const;

        static void info(std::string_view text);
        static void error(std::string_view text);
        static void warning(std::string_view text);
        static void debug(std::string_view text);

        [[nodiscard]] int row() const noexcept { return row_; }

        std::string readLine(int row, std::string_view label, std::string_view current);

    private:
        void redrawEditLine(int row, std::string_view label, const std::wstring& buffer);
        std::string wideToUtf8(const std::wstring& str);
        std::wstring utf8ToWide(std::string_view str);
        std::string fallbackReadLine(int row, std::string_view label);

        static std::string getLocalTime();

        int row_ = 1;
};
