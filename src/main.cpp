#include "console.hpp"
#include "web.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iostream>

int main(int argc, char** argv) {
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    try {
        mpds::Store store;
        mpds::Ledger ledger(store);
        if (argc == 1) mpds::console(ledger);
        else if (argc == 2 && (mpds::string(argv[1]) == "--ui" || mpds::string(argv[1]) == "--serve"))
            mpds::serve(store, mpds::string(argv[1]) == "--ui");
        else throw mpds::Error("Usage: mpds.exe [--ui | --serve]");
    } catch (const std::exception& e) {
        std::cerr << "Cannot continue: " << e.what() << '\n';
        return 1;
    }
}
