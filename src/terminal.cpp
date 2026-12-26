#include "terminal.hpp"

#include <algorithm>
#include <chrono>
#include <conio.h>
#include <iostream>
#include <print>
#include <thread>
#include <vector>

#include <windows.h>

#include "common/logger.hpp"
#include "utils/constants.hpp"
#include "utils/text.hpp"

namespace {
    bool isValidSgrParameters(const std::string_view params) {
        if (params.empty()) return false;

        bool hasDigit = false;
        for (const char ch : params) {
            if (ch >= '0' && ch <= '9') {
                hasDigit = true;
            }
            else if (ch == ';') {
                if (!hasDigit) return false;
                hasDigit = false;
            }
            else {
                return false;
            }
        }
        return hasDigit;
    }
}

Terminal::Terminal() {
    std::print(Constants::ANSIEscapes::StartAltScreenBuffer);
    std::print(Constants::ANSIEscapes::HideCursor);
}

Terminal::~Terminal() {
    std::print(Constants::ANSIEscapes::ShowCursor);
    std::print(Constants::ANSIEscapes::RestoreAltScreenBuffer);
}

std::string Terminal::renderStyledTemplate(const std::string_view fmt) {
    std::string rendered;
    rendered.reserve(fmt.size());
    std::vector<std::string_view> styles;

    for (std::size_t i = 0; i < fmt.size();) {
        const char ch = fmt[i];

        if (ch == '<' && i + 1 < fmt.size() && fmt[i + 1] == '<') {
            rendered.push_back('<');
            i += 2;
            continue;
        }

        if (ch == '<') {
            const std::size_t close = fmt.find('>', i + 1);
            if (close == std::string_view::npos) {
                rendered.push_back(ch);
                i++;
                continue;
            }

            const std::string_view tag = fmt.substr(i + 1, close - i - 1);
            if (tag == "/") {
                if (!styles.empty()) styles.pop_back();
                rendered.append(Constants::ANSIEscapes::Reset);
                for (const auto style : styles) {
                    appendSGR(rendered, style);
                }
                i = close + 1;
                continue;
            }

            if (isValidSgrParameters(tag)) {
                styles.push_back(tag);
                appendSGR(rendered, tag);
                i = close + 1;
                continue;
            }

            rendered.push_back(ch);
            i++;
            continue;
        }

        rendered.push_back(ch);
        i++;
    }

    if (!styles.empty()) {
        rendered.append(Constants::ANSIEscapes::Reset);
    }
    return rendered;
}

void Terminal::write(const std::string_view str, const bool newLine) {
    std::print("{}{}{}", str, Constants::ANSIEscapes::Reset, newLine ? "\n" : "");
    row_ += static_cast<int>(std::ranges::count(str, '\n')) + static_cast<int>(newLine);
}

void Terminal::moveTo(int row, int col) {
    std::print("\033[{};{}H", row, col);
}

void Terminal::clearAll() {
    std::print("\033[H\033[J");
    row_ = 1;
}

void Terminal::setCursorVisible(const bool visible) {
    visible ? std::print(Constants::ANSIEscapes::ShowCursor) : std::print(Constants::ANSIEscapes::HideCursor);
}

Key Terminal::waitForKey() {
    while (!kbhit()) {
        using namespace std::chrono_literals;
        std::this_thread::sleep_for(2ms);
    }

    if (const int first = getch();
        first != 0x00 && first != 0xE0
    ) {
        if (first == 0x1B) {
            return Key::Escape;
        }

        //   '\r' or '\n'
        if (first == 0x0D || first == 0x0A) {
            return Key::Enter;
        }

        if (first == '+') {
            return Key::Plus;
        }
        return Key::Unknown;
    }

    switch (getch()) {
        case 71: return Key::Home;
        case 72: return Key::Up;
        case 73: return Key::PageUp;
        case 75: return Key::Left;
        case 77: return Key::Right;
        case 79: return Key::End;
        case 80: return Key::Down;
        case 81: return Key::PageDown;
        default: return Key::Unknown;
    }
}

void Terminal::bell() const {
    std::print("\a");
}

void Terminal::redrawEditLine(const int row, const std::string_view label, const std::wstring& buffer) {
    moveTo(row, 1);
    std::print("\033[K");
    const std::string styledLabel = renderStyledTemplate(
        std::format("<32>{} ></>", Text::padRightStyled(label, 10))
    );
    std::print("│ {} {}", styledLabel, Text::stripControl(wideToUtf8(buffer)));
    std::fflush(stdout);
}

std::string Terminal::wideToUtf8(const std::wstring& ws) {
    if (ws.empty()) return {};
    const int size = WideCharToMultiByte(
        CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()),
        nullptr, 0, nullptr, nullptr
    );
    std::string out(size, '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()),
        out.data(), size, nullptr, nullptr
    );
    return out;
}

std::wstring Terminal::utf8ToWide(const std::string_view s) {
    if (s.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring out(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), size);
    return out;
}

std::optional<std::string> Terminal::readLine(const int row, const std::string_view label, const std::string_view current) {
    const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);

    DWORD originalMode = 0;
    if (!GetConsoleMode(input, &originalMode)) {
        Logger::instance().log(LogLevel::Debug, "Falling back to fallbackReadLine().");
        return fallbackReadLine(row, label);
    }
    SetConsoleMode(input, originalMode & ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_PROCESSED_INPUT));

    std::wstring buffer = utf8ToWide(current);
    bool cancelled = false;

    redrawEditLine(row, label, buffer);
    setCursorVisible(true);

    while (true) {
        wchar_t ch = 0;
        DWORD read = 0;
        if (!ReadConsoleW(input, &ch, 1, &read, nullptr) || read == 0) {
            cancelled = true;
            break;
        }

        if (ch == L'\r' || ch == L'\n') break;  //  Commit
        if (ch == L'\x1b' || ch == L'\x03') { cancelled = true; break; }   //  Abort

        if (ch == L'\b') {  //  Backspace
            if (!buffer.empty()) buffer.pop_back();
        }
        else if (ch == L'\0' || ch == 0x00E0 || ch == 0xE0) {
            wchar_t scanCode = 0;
            ReadConsoleW(input, &scanCode, 1, &read, nullptr);  //  Swallow scan code
        }
        else if (ch >= L' ') {
            buffer.push_back(ch);  //  wchar directly into buffer, no loss of Chinese characters
        }

        redrawEditLine(row, label, buffer);
    }

    SetConsoleMode(input, originalMode);
    setCursorVisible(false);

    if (cancelled) return std::nullopt;
    return wideToUtf8(buffer);
}

std::optional<std::string> Terminal::fallbackReadLine(const int row, const std::string_view label) {
    moveTo(row, 1);
    std::print("\033[K");
    const std::string styledLabel = renderStyledTemplate(
        std::format("<32>{} ></>", Text::padRightStyled(label, 10))
    );
    std::print("│ {} ", styledLabel);

    setCursorVisible(true);
    std::string input;
    const bool committed = static_cast<bool>(std::getline(std::cin, input));
    setCursorVisible(false);

    if (!committed) return std::nullopt;
    return input;
}

void Terminal::appendSGR(std::string& out, const std::string_view params) {
    out.append("\033[").append(params).push_back('m');
}
