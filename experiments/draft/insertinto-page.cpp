#include <print>
#include <string>
#include <fstream>
#include <iostream>
#include <thread>
#include <chrono>
#include <conio.h>

#ifdef _WIN32
#include <windows.h>
#endif

enum class Arrow {
    None,
    Up, Down, Left, Right,
    Enter, Escape
};

Arrow readKey() {
    const int first = getch();
    if (first != 0x00 && first != 0xE0) {
        //  Carriage return
        if (first == 0x1B) {
            return Arrow::Escape;
        }

        if (first == 0x0D || first == 0x0A) {
            return Arrow::Enter;
        }
        return Arrow::None;
    }

    switch (getch()) {
        case 72: return Arrow::Up;
        case 80: return Arrow::Down;
        case 75: return Arrow::Left;
        case 77: return Arrow::Right;
        default: return Arrow::None;
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    constexpr std::array<std::string_view, 6> fields = {"Name", "Phone", "Group", "Email", "Address", "Note"};

    std::array<std::string, 6> input;
    int choice = 0;

    std::print("\033[?1049h\033[?25l");

    const auto drawUI = [&] {
        std::print("\033[H\033[JInsert a contact.\nInstruction: Required Field; [Optional Field]\n\n");
        for (int i = 0; i < std::ssize(fields); ++i) {
            std::string displayVal = input[i].empty() ? "<empty>" : input[i];
            std::println("    {:<15} {} {}",
                fields[i],
                (i == choice ? "\033[32m>\033[0m" : "·"),
                displayVal);
        }
    };

    bool shouldStop = false;

    do {
        drawUI();

        while (!kbhit()) {
            using namespace std::chrono_literals;
            std::this_thread::sleep_for(2ms);
        }

        switch (readKey()) {
            case Arrow::Up: {
                choice = (choice - 1 + fields.size()) % fields.size();
                break;
            }
            case Arrow::Down: {
                choice = (choice + 1) % fields.size();
                break;
            }
            case Arrow::Enter: {
                int targetRow = choice + 4;
                std::print("\033[{};1H\033[K", targetRow);
                std::print("    {:<15} {} ", fields[choice], "\033[32m>\033[0m");
                std::print("\033[?25h");
                std::string newVal;
                std::getline(std::cin, newVal);
                input[choice] = newVal;
                std::print("\033[?25l");
                break;
            }
            case Arrow::Escape: {
                shouldStop = true;
                break;
            }
            default:
                break;
        }
    } while (!shouldStop);
    std::print("\033[?25h\033[?1049l");

    std::ofstream outFile("contact.csv");
    bool first = true;
    for (const auto& field : input) {
        if (!first) {
            outFile << ",";
        }
        first = false;
        outFile << field;
    }
}
