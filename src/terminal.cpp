#include "terminal.hpp"

#include <algorithm>
#include <chrono>
#include <conio.h>
#include <iostream>
#include <print>
#include <thread>

#include <windows.h>

#include "utils/constants.hpp"

Terminal::Terminal() {
    std::print(Constants::ANSIEscapes::StartAltScreenBuffer);
    std::print(Constants::ANSIEscapes::HideCursor);
}

Terminal::~Terminal() {
    std::print(Constants::ANSIEscapes::ShowCursor);
    std::print(Constants::ANSIEscapes::RestoreAltScreenBuffer);
}

void Terminal::write(std::string str, const bool newLine) {
    std::print("{}{}", str, newLine? "\n": "");
    row_ += static_cast<int>(std::ranges::count(str, '\n')) + static_cast<int>(newLine);
}

void Terminal::moveTo(int row, int col) {
    //  Might not work, requires testing
    std::print("\033[{};{}H", row, col);
}

void Terminal::clearAll() {
    std::print("\033[H\033[J");
    row_ = 1;
}

void Terminal::setCursorVisible(const bool visible) {
    visible ? std::print(Constants::ANSIEscapes::ShowCursor) : std::print(Constants::ANSIEscapes::HideCursor);
}

void Terminal::waitForKey() {
    while (!kbhit()) {
        using namespace std::chrono_literals;
        std::this_thread::sleep_for(2ms);
    }
}

Key Terminal::readKey() {
    const int first = getch();
    if (first != 0x00 && first != 0xE0) {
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
    std::print("    \033[32m{:<15} >\033[0m {}", label, wideToUtf8(buffer));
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
    std::print("    \033[32m{:<15} >\033[0m ", label);

    setCursorVisible(true);
    std::string input;
    const bool committed = static_cast<bool>(std::getline(std::cin, input));
    setCursorVisible(false);

    if (!committed) return std::nullopt;
    return input;
}

