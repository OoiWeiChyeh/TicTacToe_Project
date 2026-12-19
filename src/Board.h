#pragma once

#include <cstdint>
#include <vector>

#include "Types.h"

// An NxN grid that knows how to find K in a row. It knows nothing about turns,
// variants or players; those rules live in the GameState classes.
class Board {
public:
    Board(int size, int winLength);

    int size() const { return size_; }
    int winLength() const { return winLength_; }
    bool isInside(int row, int col) const;
    char at(int row, int col) const;
    void set(int row, int col, char mark);
    bool isFull() const { return filled_ == size_ * size_; }
    int filled() const { return filled_; }

    // Only lines through (row, col) are checked, since the latest mark is the
    // only one that can have completed a line.
    bool hasLineThrough(int row, int col) const;
    std::vector<Move> lineThrough(int row, int col) const;

    // Updated on every set(), so reading it costs nothing.
    std::uint64_t hash() const { return hash_; }

private:
    int size_;
    int winLength_;
    int filled_;
    std::uint64_t hash_;
    std::vector<std::vector<char>> cells_;

    int runLength(int row, int col, int dRow, int dCol) const;
};

// splitmix64 finaliser. Spreads small integers over 64 bits for hashing
// positions. It is NOT a cryptographic hash.
std::uint64_t mixBits(std::uint64_t value);
