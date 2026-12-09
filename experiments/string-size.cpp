#include <string>
#include <print>

#ifdef WIN32
#include <windows.h>
#endif

int main() {
#ifdef WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::string s1 = "Hello, world!";
    std::println("The size of {:s} is {:d}", s1, s1.size());
    //  The size of "Hello, world!" is 13

    std::string s2 = "你好，世界！";
    std::println("The size of {:s} is {:d}", s2, s2.size());
    //  The size of "你好，世界！" is 18
}
