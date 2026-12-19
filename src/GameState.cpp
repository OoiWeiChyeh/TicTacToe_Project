#include "GameState.h"

#include <algorithm>
#include <stdexcept>

#include "LineGame.h"
#include "UltimateGame.h"

std::string variantName(Variant variant) {
    switch (variant) {
        case Variant::Classic: return "Classic";
        case Variant::Misere: return "Misere";
        case Variant::Infinity: return "Infinity";
        case Variant::Ultimate: return "Ultimate";
    }
    return "Unknown";
}

std::string difficultyName(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy: return "Easy";
        case Difficulty::Medium: return "Medium";
        case Difficulty::Hard: return "Hard";
    }
    return "Unknown";
}

std::string describe(const GameConfig& config) {
    if (config.variant == Variant::Ultimate) return "Ultimate";
    const std::string n = std::to_string(config.size);
    return variantName(config.variant) + " " + n + "x" + n + ", " +
           std::to_string(config.winLength) + " in a row";
}

GameState::GameState(const GameConfig& config)
    : config_(config), toMove_(PLAYER_X), outcome_(Outcome::InProgress) {
    if (!config.isValid()) throw std::invalid_argument("Invalid game configuration");
}

std::unique_ptr<GameState> GameState::create(const GameConfig& config) {
    if (config.variant == Variant::Ultimate) {
        return std::unique_ptr<GameState>(new UltimateGame());
    }
    return std::unique_ptr<GameState>(new LineGame(config));
}

void GameState::apply(const Move& move) {
    Record record;
    record.move = move;
    record.player = toMove_;
    outcome_ = doApply(record);
    history_.push(record);
    toMove_ = opponentOf(toMove_);
}

void GameState::revert() {
    const Record record = history_.top();
    history_.pop();
    doRevert(record);
    toMove_ = record.player;
    outcome_ = Outcome::InProgress;
}

bool GameState::play(const Move& move) {
    if (isOver() || !isLegal(move)) return false;
    redo_ = std::stack<Move>();
    apply(move);
    return true;
}

bool GameState::undo() {
    if (history_.empty()) return false;
    redo_.push(history_.top().move);
    revert();
    return true;
}

bool GameState::redo() {
    if (redo_.empty()) return false;
    const Move move = redo_.top();
    redo_.pop();
    apply(move);
    return true;
}

Move GameState::lastMove() const {
    return history_.empty() ? Move() : history_.top().move;
}

std::vector<Move> GameState::moveList() const {
    std::stack<Record> copy = history_;  // std::stack cannot be iterated.
    std::vector<Move> moves;
    while (!copy.empty()) {
        moves.push_back(copy.top().move);
        copy.pop();
    }
    std::reverse(moves.begin(), moves.end());
    return moves;
}

std::vector<Move> GameState::legalMoves() const {
    std::vector<Move> moves;
    if (isOver()) return moves;
    for (int row = 0; row < gridSize(); ++row) {
        for (int col = 0; col < gridSize(); ++col) {
            if (isLegal(Move(row, col))) moves.push_back(Move(row, col));
        }
    }
    return moves;
}
