/**
 * @file terminal.hpp
 * @brief Terminal interface and implementation.
 */

#pragma once

#include <format>
#include <optional>
#include <string>
#include <string_view>

#include "utils/keypress.hpp"

/**
 * @class Terminal
 * @brief Terminal interface and implementation.
 */
class Terminal final {
    //  Looks more like a static class
    public:
        /**
         * @brief Constructs a new Terminal object.
         * Also starts an alt screen buffer and hides the cursor.
         */
        Terminal();

        /**
         * @brief Destroys the Terminal object.
         * Restores the original screen buffer and shows the cursor.
         */
        ~Terminal();

        /**
         * @brief Prints the formatted string to the terminal.
         * @details The format template may contain SGR style markup tags; arguments are printed literally.
         * @param fmt The format string.
         * @param args The arguments for the format string.
         */
        template <class... Args>
        requires (sizeof...(Args) >= 1)
        void print(std::format_string<Args...> fmt, Args&&... args) {
            this->write(renderStyledTemplate(std::format(fmt, std::forward<Args>(args)...)));
        }

        /**
         * @brief Prints the string to the terminal.
         * @details The format template may contain SGR style markup tags; arguments are printed literally.
         * @param str The string to print.
         */
        void print(const std::string_view str) {
            this->write(renderStyledTemplate(str));
        }

        /**
         * @brief Prints the formatted string to the terminal and adds a newline.
         * @details The format template may contain SGR style markup tags; arguments are printed literally.
         * @param fmt The format string.
         * @param args The arguments for the format string.
         */
        template <class... Args>
        requires (sizeof...(Args) >= 1)
        void println(std::format_string<Args...> fmt, Args&&... args) {
            this->write(renderStyledTemplate(std::format(fmt, std::forward<Args>(args)...)), true);
        }

        /**
         * @brief Prints the string to the terminal and adds a newline.
         * @details The format template may contain SGR style markup tags; arguments are printed literally.
         * @param str The string to print.
         */
        void println(const std::string_view str) {
            this->write(renderStyledTemplate(str), true);
        }

        /**
         * @brief Moves the cursor to the specified row and column.
         * @param row The row to move the cursor to.
         * @param col The column to move the cursor to.
         */
        void moveTo(int row, int col);

        /**
         * @brief Clears the entire terminal screen.
         */
        void clearAll();

        /**
         * @brief Sets the visibility of the cursor.
         * @param visible Whether the cursor should be visible.
         */
        void setCursorVisible(bool visible);

        /**
         * @brief Blocks until a key is pressed, then returns it.
         * @return The pressed key.
         */
        [[nodiscard]] static Key waitForKey();

        /**
         * @brief Rings the terminal bell.
         */
        void bell() const;

        /**
         * @brief Gets the current row of the cursor.
         * @return The current row of the cursor.
         */
        [[nodiscard]] int row() const noexcept { return row_; }

        /**
         * @brief Reads a line of text from the terminal.
         * @param row The row to read the text at.
         * @param label The label to display before reading the text.
         * @param current The current text to display.
         * @return The read text, or std::nullopt when the edit was canceled.
         */
        std::optional<std::string> readLine(int row, std::string_view label, std::string_view current);

    private:
        static std::string renderStyledTemplate(std::string_view fmt);
        void redrawEditLine(int row, std::string_view label, const std::wstring& buffer);
        std::string wideToUtf8(const std::wstring& str);
        std::wstring utf8ToWide(std::string_view str);
        std::optional<std::string> fallbackReadLine(int row, std::string_view label);

        void write(std::string_view str, bool newLine = false);
        static void appendSGR(std::string& out, std::string_view params);

        int row_ = 1;
};
