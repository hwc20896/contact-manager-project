#include <print>
#include <string>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::string stash;
    std::println("You should input it here: \nSome gibberish comes here\nSome gibberish comes here");
    std::print("\033[1;27H");
    std::getline(std::cin, stash);
    std::println("\033[5HYour input: {}", stash);
}

