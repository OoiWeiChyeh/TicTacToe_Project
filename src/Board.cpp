#include "Board.h"

#include <stdexcept>

namespace {
const int DIRECTIONS[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

std::uint64_t cellKey(int row, int col, char mark) {
    return mixBits(static_cast<std::uint64_t>(row * 64 + col) * 256 +
                   static_cast<unsigned char>(mark));
}
}  // namespace

std::uint64_t mixBits(std::uint64_t value) {
    value += 0x9E3779B97F4A7C15ULL;
    value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ULL;
    value = (value ^ (value >> 27)) * 0x94D049BB133111EBULL;
    return value ^ (value >> 31);
}

Board::Board(int size, int winLength)
    : size_(size), winLength_(winLength), filled_(0), hash_(0) {
    if (size < MIN_BOARD_SIZE || size > MAX_BOARD_SIZE || winLength < 3 || winLength > size) {
        throw std::invalid_argument("Unsupported board size or win length");
    }
    cells_.assign(size, std::vector<char>(size, EMPTY));
}

bool Board::isInside(int row, int col) const {
    return row >= 0 && row < size_ && col >= 0 && col < size_;
}

char Board::at(int row, int col) const {
    if (!isInside(row, col)) throw std::out_of_range("Board::at outside the grid");
    return cells_[row][col];
}

void Board::set(int row, int col, char mark) {
    if (!isInside(row, col)) throw std::out_of_range("Board::set outside the grid");
    char& cell = cells_[row][col];
    if (cell != EMPTY) {
        hash_ ^= cellKey(row, col, cell);
        --filled_;
    }
    cell = mark;
    if (cell != EMPTY) {
        hash_ ^= cellKey(row, col, cell);
        ++filled_;
    }
}

int Board::runLength(int row, int col, int dRow, int dCol) const {
    const char mark = cells_[row][col];
    int count = 0;
    while (isInside(row, col) && cells_[row][col] == mark) {
        ++count;
        row += dRow;
        col += dCol;
    }
    return count;
}

bool Board::hasLineThrough(int row, int col) const {
    if (!isInside(row, col) || cells_[row][col] == EMPTY) return false;
    for (const auto& d : DIRECTIONS) {
        // The starting cell is counted in both directions, hence the -1.
        const int total = runLength(row, col, d[0], d[1]) + runLength(row, col, -d[0], -d[1]) - 1;
        if (total >= winLength_) return true;
    }
    return false;
}

std::vector<Move> Board::lineThrough(int row, int col) const {
    std::vector<Move> line;
    if (!isInside(row, col) || cells_[row][col] == EMPTY) return line;
    for (const auto& d : DIRECTIONS) {
        const int forward = runLength(row, col, d[0], d[1]);
        const int backward = runLength(row, col, -d[0], -d[1]);
        if (forward + backward - 1 < winLength_) continue;
        // One move can complete two lines, so keep going and collect them all.
        for (int step = -(backward - 1); step < forward; ++step) {
            line.push_back(Move(row + step * d[0], col + step * d[1]));
        }
    }
    return line;
}
