#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

#include "ConsoleUI.h"
#include "GameEngine.h"

int main(int argc, char* argv[]) {
    DisplayOptions options;
    bool benchmark = false;
    const char* noColor = std::getenv("NO_COLOR");
    if (noColor && *noColor) options.color = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--ascii") {
            options.unicode = false;
        } else if (arg == "--no-color") {
            options.color = false;
        } else if (arg == "--benchmark") {
            benchmark = true;
        } else {
            const bool help = arg == "--help";
            (help ? std::cout : std::cerr)
                << "Usage: tictactoe [--ascii] [--no-color] [--benchmark] [--help]\n";
            return help ? 0 : 2;
        }
    }

    ConsoleUI ui(options);
    try {
        GameEngine engine(ui, "leaderboard.txt");
        if (benchmark) {
            engine.runBenchmark();
        } else {
            engine.run();
        }
    } catch (const InputClosed&) {
        ui.message("\nInput closed, exiting.");
    } catch (const std::exception& error) {
        std::cerr << "Unexpected error: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
