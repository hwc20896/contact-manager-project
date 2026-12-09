#ifdef WIN32
#include <windows.h>
#endif

#include "displayer.hpp"

int main() {
    //  This is crucial, because without this,
    //  chinese characters will be printed as GBK while stored in UTF-8
#ifdef WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::freopen("debug.log", "w", stderr);
    Displayer("contacts.csv").run();
}
