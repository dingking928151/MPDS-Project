#include "console.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iostream>

int main() {
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    try {
        mpds::Store store;
        mpds::Ledger ledger(store);
        mpds::console(ledger);
    } catch (const std::exception& e) {
        std::cerr << "Cannot continue: " << e.what() << '\n';
        return 1;
    }
}
