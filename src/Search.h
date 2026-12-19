#pragma once

#include <chrono>
#include <cstdint>
#include <random>
#include <vector>

#include "GameState.h"

struct SearchLimits {
    int maxDepth;
    int timeMs;      // 0 means no time limit.
    bool alphaBeta;  // Switches exist so the benchmark can compare them.
    bool useTable;
    bool iterative;

    SearchLimits() : maxDepth(81), timeMs(0), alphaBeta(true), useTable(true), iterative(true) {}
};

struct SearchResult {
    Move move;
    int score;  // From the point of view of the side to move.
    int depth;  // Deepest iteration that finished.
    std::uint64_t nodes;
    std::uint64_t cutoffs;
    std::uint64_t tableHits;
    double milliseconds;
    bool solved;  // True when the result is exact, not a heuristic guess.

    SearchResult()
        : score(0), depth(0), nodes(0), cutoffs(0), tableHits(0), milliseconds(0), solved(false) {}
};

// Minimax in its negamax form, with alpha-beta pruning, iterative deepening and
// a transposition table. Works on any GameState, so each variant gets it free.
class Search {
public:
    static const int WIN_SCORE = 100000000;

    explicit Search(std::uint32_t seed);

    SearchResult findBestMove(const GameState& state, const SearchLimits& limits);
    static bool isDecisive(int score);

private:
    enum class Bound : std::uint8_t { None, Exact, Lower, Upper };

    struct Entry {
        std::uint64_t key;
        int score;
        std::int8_t row;
        std::int8_t col;
        std::int8_t depth;
        Bound bound;
        Entry() : key(0), score(0), row(-1), col(-1), depth(-1), bound(Bound::None) {}
    };

    std::vector<Entry> table_;
    GameConfig tableConfig_;
    std::mt19937 random_;
    SearchLimits limits_;
    SearchResult stats_;
    std::chrono::steady_clock::time_point deadline_;
    bool aborted_;

    int negamax(GameState& state, int depth, int ply, int alpha, int beta);
    bool outOfTime();
    static void orderMoves(std::vector<Move>& moves, const Move& first, int gridSize);
};
