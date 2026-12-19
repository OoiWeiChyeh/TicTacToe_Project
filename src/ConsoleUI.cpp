#include "ConsoleUI.h"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <thread>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004  // Missing from older headers.
#endif
#else
#include <unistd.h>
#endif

#include "LineGame.h"
#include "TextUtil.h"
#include "UltimateGame.h"

namespace {
const char* const X_COLOR = "\033[1;34m";
const char* const O_COLOR = "\033[1;31m";
const char* const WIN_COLOR = "\033[1;30;42m";
const char* const HINT_COLOR = "\033[1;33m";
const char* const DIM_COLOR = "\033[2m";
const char* const BOLD = "\033[1m";
const char* const RESET = "\033[0m";

// UTF-8 bytes are spelled out so the source does not depend on how a compiler
// guesses its encoding. Order: left, fill, thin join, thick join, right.
const char* const TOP[5] = {"\xE2\x95\x94", "\xE2\x95\x90", "\xE2\x95\xA4", "\xE2\x95\xA6",
                            "\xE2\x95\x97"};
const char* const THIN[5] = {"\xE2\x95\x9F", "\xE2\x94\x80", "\xE2\x94\xBC", "\xE2\x95\xAB",
                             "\xE2\x95\xA2"};
const char* const THICK[5] = {"\xE2\x95\xA0", "\xE2\x95\x90", "\xE2\x95\xAA", "\xE2\x95\xAC",
                              "\xE2\x95\xA3"};
const char* const BOTTOM[5] = {"\xE2\x95\x9A", "\xE2\x95\x90", "\xE2\x95\xA7", "\xE2\x95\xA9",
                               "\xE2\x95\x9D"};
const char* const ASCII_THIN[5] = {"+", "-", "+", "+", "+"};
const char* const ASCII_THICK[5] = {"+", "=", "+", "+", "+"};
const char* const WALL = "\xE2\x95\x91";
const char* const DIVIDER = "\xE2\x94\x82";
const char* const DOT = "\xC2\xB7";
}  // namespace

ConsoleUI::ConsoleUI(const DisplayOptions& options)
    : options_(options), oldCodePage_(0), oldMode_(0), modeChanged_(false) {
#ifdef _WIN32
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(out, &mode)) {
        // The console has to be asked before it understands escape codes.
        oldMode_ = mode;
        modeChanged_ = SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
        if (!modeChanged_) {
            options_.color = false;
            options_.interactive = false;
        }
        oldCodePage_ = GetConsoleOutputCP();
        if (options_.unicode && !SetConsoleOutputCP(CP_UTF8)) options_.unicode = false;
    } else {
        options_.color = false;
        options_.interactive = false;
    }
#else
    if (!isatty(STDOUT_FILENO)) {
        options_.color = false;
        options_.interactive = false;
    }
#endif
}

ConsoleUI::~ConsoleUI() {
    std::cout.flush();
#ifdef _WIN32
    // Leave the terminal the way it was found.
    if (modeChanged_) SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), oldMode_);
    if (oldCodePage_ != 0) SetConsoleOutputCP(oldCodePage_);
#endif
}

std::string ConsoleUI::paint(const std::string& text, const char* code) const {
    return options_.color ? code + text + RESET : text;
}

void ConsoleUI::clear() const {
    // Replaces system("cls"), which starts a whole shell just to wipe a screen.
    if (options_.interactive) std::cout << "\033[2J\033[3J\033[H";
}

void ConsoleUI::title(const std::string& heading) const {
    const std::size_t width = 48;
    const std::string bar(width, '=');
    const std::size_t pad = heading.size() < width ? (width - heading.size()) / 2 : 0;
    std::cout << bar << "\n" << std::string(pad, ' ') << paint(heading, BOLD) << "\n" << bar << "\n";
}

void ConsoleUI::message(const std::string& line) const {
    std::cout << line << std::endl;
}

void ConsoleUI::pause(int milliseconds) const {
    if (options_.interactive) std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

// position: -1 for the top edge, size - 1 for the bottom edge, otherwise the
// row that sits just above this rule.
std::string ConsoleUI::horizontalRule(int size, int block, int position) const {
    const bool top = position == -1;
    const bool bottom = position == size - 1;
    const bool thick = top || bottom || (block > 0 && (position + 1) % block == 0);
    const char* const* glyph = thick ? ASCII_THICK : ASCII_THIN;
    if (options_.unicode) glyph = top ? TOP : bottom ? BOTTOM : thick ? THICK : THIN;

    std::string line = std::string("    ") + glyph[0];
    for (int col = 0; col < size; ++col) {
        for (int i = 0; i < 3; ++i) line += glyph[1];
        if (col == size - 1) {
            line += glyph[4];
        } else {
            line += block > 0 && (col + 1) % block == 0 ? glyph[3] : glyph[2];
        }
    }
    return line + "\n";
}

void ConsoleUI::renderBoard(const GameState& state, const Move& hint) const {
    const int size = state.gridSize();
    const UltimateGame* ultimate = dynamic_cast<const UltimateGame*>(&state);
    const LineGame* lineGame = dynamic_cast<const LineGame*>(&state);
    const int block = ultimate ? 3 : 0;
    const std::vector<Move> winners = state.winningCells();
    const Move last = state.lastMove();
    const Move expiring = lineGame ? lineGame->expiringMark() : Move();

    const std::string wall = options_.unicode ? WALL : "|";
    const std::string divider = options_.unicode ? DIVIDER : (block > 0 ? ":" : "|");

    std::string out = "\n     ";
    for (int col = 0; col < size; ++col) out += " " + std::to_string(col + 1) + "  ";
    out += "\n" + horizontalRule(size, block, -1);

    for (int row = 0; row < size; ++row) {
        out += "  " + std::to_string(row + 1) + " " + wall;
        for (int col = 0; col < size; ++col) {
            const Move here(row, col);
            const char mark = state.cellAt(row, col);
            const bool winning = std::find(winners.begin(), winners.end(), here) != winners.end();
            std::string left = " ";
            std::string right = " ";
            std::string cell(1, mark);
            const char* color = mark == PLAYER_X ? X_COLOR : O_COLOR;

            if (winning) {
                // Brackets keep the winning line visible without colour.
                color = WIN_COLOR;
                left = "[";
                right = "]";
            } else if (here == hint) {
                cell = "?";
                color = HINT_COLOR;
            } else if (here == expiring) {
                cell = mark == PLAYER_X ? "x" : "o";
                color = DIM_COLOR;
            } else if (mark == EMPTY) {
                if (ultimate && ultimate->isBoardPlayable(UltimateGame::boardIndex(here))) {
                    cell = options_.unicode ? DOT : ".";
                }
                color = HINT_COLOR;
            } else if (here == last) {
                left = "(";
                right = ")";
            }
            out += cell == " " ? "   " : paint(left + cell + right, color);
            out += col == size - 1 || (block > 0 && (col + 1) % block == 0) ? wall : divider;
        }
        out += "\n" + horizontalRule(size, block, row);
    }

    if (ultimate) {
        out += "\n  Small boards:  ";
        for (int i = 0; i < 9; ++i) {
            if (i > 0 && i % 3 == 0) out += " / ";
            const char owner = ultimate->boardOwner(i);
            if (owner == PLAYER_X) {
                out += paint("X", X_COLOR);
            } else if (owner == PLAYER_O) {
                out += paint("O", O_COLOR);
            } else {
                out += owner == DRAWN ? "#" : "-";
            }
        }
        out += "   (# drawn, - open)\n";
    }
    std::cout << out << std::endl;
}

std::string ConsoleUI::askLine(const std::string& prompt) const {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) throw InputClosed();
    return text::trim(line);
}

int ConsoleUI::askNumber(const std::string& prompt, int min, int max, int defaultValue) const {
    const std::string range = std::to_string(min) + " to " + std::to_string(max);
    const std::string full = prompt + " (" + range + ") [" + std::to_string(defaultValue) + "]: ";
    while (true) {
        const std::string line = askLine(full);
        int value = defaultValue;
        if (line.empty() || text::parseInt(line, min, max, value)) return value;
        message("Please enter a number from " + range + ".");
    }
}

bool ConsoleUI::askYesNo(const std::string& prompt, bool defaultValue) const {
    while (true) {
        const std::string answer = text::lower(askLine(prompt + (defaultValue ? " [Y/n]: " : " [y/N]: ")));
        if (answer.empty()) return defaultValue;
        if (answer == "y" || answer == "yes") return true;
        if (answer == "n" || answer == "no") return false;
        message("Please answer y or n.");
    }
}

std::string ConsoleUI::askName(const std::string& prompt, const std::string& defaultName,
                               const std::string& taken) const {
    const std::string suffix = defaultName.empty() ? ": " : " [" + defaultName + "]: ";
    while (true) {
        std::string name = askLine(prompt + suffix);
        if (name.empty()) name = defaultName;
        std::string problem = text::nameProblem(name);
        if (problem.empty() && text::lower(name) == text::lower(taken)) {
            problem = "Both players cannot share a name.";
        }
        if (problem.empty()) return name;
        message(problem);
    }
}

bool ConsoleUI::parseAction(const std::string& line, int gridSize, Action& action) {
    const std::string word = text::lower(text::trim(line));
    const struct {
        const char* full;
        const char* brief;
        Action::Type type;
    } commands[] = {{"undo", "u", Action::Type::Undo}, {"redo", "r", Action::Type::Redo},
                    {"hint", "h", Action::Type::Hint}, {"save", "s", Action::Type::Save},
                    {"help", "?", Action::Type::Help}, {"quit", "q", Action::Type::Quit}};
    for (const auto& command : commands) {
        if (word == command.full || word == command.brief) {
            action = Action(command.type);
            return true;
        }
    }
    const std::size_t split = word.find_first_of(" ,");
    if (split == std::string::npos) return false;
    const std::size_t second = word.find_first_not_of(" ,", split);
    int row = 0;
    int col = 0;
    if (second == std::string::npos || !text::parseInt(word.substr(0, split), 1, gridSize, row) ||
        !text::parseInt(word.substr(second), 1, gridSize, col)) {
        return false;
    }
    action = Action(Move(row - 1, col - 1));
    return true;
}

Action ConsoleUI::askAction(const GameState& state, const std::string& name) const {
    const std::string prompt =
        name + " (" + state.toMove() + "), enter row and column, or ? for commands: ";
    while (true) {
        Action action(Action::Type::Help);
        if (!parseAction(askLine(prompt), state.gridSize(), action)) {
            message("Try something like 2 3, with numbers from 1 to " +
                    std::to_string(state.gridSize()) + ".");
            continue;
        }
        if (action.type == Action::Type::Move && !state.isLegal(action.move)) {
            const bool taken = state.cellAt(action.move.row, action.move.col) != EMPTY;
            message(taken ? "That cell is already taken."
                          : "You have to play in a small board that shows dots.");
            continue;
        }
        return action;
    }
}

void ConsoleUI::waitForEnter() const {
    askLine("Press Enter to continue...");
}
