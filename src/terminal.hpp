#pragma once

#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <print>
#include <utility>
#include "utils/keypress.hpp"

class Terminal final {
    //  Looks more like a static class
    public:
        Terminal();
        ~Terminal();

        template <class... Args>
        void print(std::format_string<Args...> fmt, Args&&... args) {
            this->write(std::format(fmt, std::forward<Args>(args)...));
        }

        template <class... Args>
        void println(std::format_string<Args...> fmt, Args&&... args) {
            this->write(std::format(fmt, std::forward<Args>(args)...), true);
        }
        void moveTo(int row, int col);
        void clearAll();
        void setCursorVisible(bool visible);

        ///  Blocks until a key is pressed.
        static void waitForKey();
        [[nodiscard]] static Key readKey();

        void bell() const;

        [[nodiscard]] int row() const noexcept { return row_; }

        ///  Returns the committed text, or std::nullopt when the edit was canceled.
        std::optional<std::string> readLine(int row, std::string_view label, std::string_view current);

    private:
        void redrawEditLine(int row, std::string_view label, const std::wstring& buffer);
        std::string wideToUtf8(const std::wstring& str);
        std::wstring utf8ToWide(std::string_view str);
        std::optional<std::string> fallbackReadLine(int row, std::string_view label);

        void write(std::string str, bool newLine = false);

        int row_ = 1;
};
