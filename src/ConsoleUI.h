#pragma once

#include <stdexcept>
#include <string>
#include <vector>

#include "GameState.h"
#include "Player.h"

// Thrown when input ends (Ctrl+Z, Ctrl+D or a closed pipe). main() catches it,
// so the game exits cleanly instead of asking the same question forever.
struct InputClosed : std::runtime_error {
    InputClosed() : std::runtime_error("input closed") {}
};

struct DisplayOptions {
    bool color;
    bool unicode;
    bool interactive;  // Clear the screen and pause between moves.
    DisplayOptions() : color(true), unicode(true), interactive(true) {}
};

class ConsoleUI {
public:
    explicit ConsoleUI(const DisplayOptions& options);
    ~ConsoleUI();
    ConsoleUI(const ConsoleUI&) = delete;
    ConsoleUI& operator=(const ConsoleUI&) = delete;

    void clear() const;
    void title(const std::string& heading) const;
    void message(const std::string& line) const;
    void pause(int milliseconds) const;
    void renderBoard(const GameState& state, const Move& hint = Move()) const;

    std::string askLine(const std::string& prompt) const;
    // An empty answer picks the default, shown in square brackets.
    int askNumber(const std::string& prompt, int min, int max, int defaultValue) const;
    bool askYesNo(const std::string& prompt, bool defaultValue) const;
    std::string askName(const std::string& prompt, const std::string& defaultName,
                        const std::string& taken) const;
    Action askAction(const GameState& state, const std::string& name) const;
    void waitForEnter() const;

    // Understands "2 3", "2,3" and the command words.
    static bool parseAction(const std::string& line, int gridSize, Action& action);

private:
    DisplayOptions options_;
    unsigned int oldCodePage_;
    unsigned long oldMode_;
    bool modeChanged_;

    std::string paint(const std::string& text, const char* code) const;
    std::string horizontalRule(int size, int block, int position) const;
};
