#include <cstdlib>
#include <iostream>
#include <string>

#include "fittrack/cli.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);  // Türkçe karakterler için
#endif
    std::string dir = "fittrack_data";
    if (const char* env = std::getenv("FITTRACK_DIR")) dir = env;

    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--data-dir" && i + 1 < argc) {
            dir = argv[++i];
        } else if (a == "--version") {
            std::cout << "fittrack 1.0.0\n";
            return 0;
        } else if (a == "--help" || a == "-h") {
            std::cout << "Kullanım: fittrack [--data-dir <klasör>] [--version] [--help]\n"
                         "  Veri klasörü: --data-dir, FITTRACK_DIR ortam değişkeni veya ./fittrack_data\n";
            return 0;
        } else {
            std::cerr << "Bilinmeyen argüman: " << a << "\n";
            return 1;
        }
    }

    fittrack::Storage storage(dir);
    fittrack::Tracker tracker(storage.load());
    return fittrack::runCli(tracker, storage);
}
