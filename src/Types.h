#pragma once

#include <string>

// Marks are plain chars so a board can be printed or compared directly.
const char EMPTY = ' ';
const char PLAYER_X = 'X';
const char PLAYER_O = 'O';
const char DRAWN = '#';  // Only used for a drawn small board in Ultimate mode.

inline char opponentOf(char mark) {
    return mark == PLAYER_X ? PLAYER_O : PLAYER_X;
}

// Zero-based grid position. Ultimate mode also uses this, on a 9x9 grid.
struct Move {
    int row;
    int col;

    Move() : row(-1), col(-1) {}
    Move(int r, int c) : row(r), col(c) {}

    bool isValid() const { return row >= 0 && col >= 0; }
    bool operator==(const Move& other) const { return row == other.row && col == other.col; }
    bool operator!=(const Move& other) const { return !(*this == other); }
};

enum class Variant { Classic, Misere, Infinity, Ultimate };
enum class Difficulty { Easy, Medium, Hard };
enum class Outcome { InProgress, XWins, OWins, Draw };

inline Outcome winFor(char mark) {
    return mark == PLAYER_X ? Outcome::XWins : Outcome::OWins;
}

const int MIN_BOARD_SIZE = 3;
const int MAX_BOARD_SIZE = 9;  // Keeps every row and column label to one digit.

struct GameConfig {
    Variant variant;
    int size;
    int winLength;

    GameConfig() : variant(Variant::Classic), size(3), winLength(3) {}
    GameConfig(Variant v, int n, int k) : variant(v), size(n), winLength(k) {}

    bool isValid() const {
        if (variant == Variant::Ultimate) return size == 3 && winLength == 3;
        return size >= MIN_BOARD_SIZE && size <= MAX_BOARD_SIZE &&
               winLength >= 3 && winLength <= size;
    }
};

std::string variantName(Variant variant);
std::string difficultyName(Difficulty difficulty);
std::string describe(const GameConfig& config);
