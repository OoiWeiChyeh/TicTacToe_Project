#pragma once

#include <cstdint>
#include <random>

#include "Player.h"
#include "Search.h"

class AIPlayer : public Player {
public:
    static const int HARD_TIME_MS = 2000;

    AIPlayer(Difficulty difficulty, std::uint32_t seed);

    bool isHuman() const override { return false; }
    std::string kind() const override { return kindOf(difficulty_); }
    Action nextAction(const GameState& state, ConsoleUI& ui) override;

    // The decision on its own, with no console involved.
    Move chooseMove(const GameState& state);
    const SearchResult& lastSearch() const { return lastSearch_; }

    static std::string kindOf(Difficulty difficulty);
    static std::uint32_t freshSeed();

private:
    Difficulty difficulty_;
    std::mt19937 random_;
    std::unique_ptr<Search> search_;  // Only Hard needs the table.
    SearchResult lastSearch_;

    Move chooseRandom(const std::vector<Move>& moves);
    Move chooseMedium(const GameState& state);
};
