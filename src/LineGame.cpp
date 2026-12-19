#include "LineGame.h"

#include <algorithm>
#include <cstdlib>

namespace {
// Value of an open window holding n marks of one colour. Capped so the sum over
// a 9x9 board stays well under the score of a real win.
const int WINDOW_VALUE[10] = {0, 1, 10, 100, 1000, 10000, 50000, 50000, 50000, 50000};
const int DIRECTIONS[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

// From this size up the search only looks near existing marks.
const int NEIGHBOUR_ONLY_SIZE = 6;
}  // namespace

LineGame::LineGame(const GameConfig& config)
    : GameState(config), board_(config.size, config.winLength) {}

std::unique_ptr<GameState> LineGame::clone() const {
    return std::unique_ptr<GameState>(new LineGame(*this));
}

bool LineGame::isLegal(const Move& move) const {
    return board_.isInside(move.row, move.col) && board_.at(move.row, move.col) == EMPTY;
}

Outcome LineGame::doApply(Record& record) {
    if (isInfinity()) {
        std::deque<Move>& marks = marksOf(record.player);
        if (static_cast<int>(marks.size()) == config().winLength) {
            record.erased = marks.front();
            marks.pop_front();
            board_.set(record.erased.row, record.erased.col, EMPTY);
        }
        marks.push_back(record.move);
    }
    board_.set(record.move.row, record.move.col, record.player);

    if (board_.hasLineThrough(record.move.row, record.move.col)) {
        const bool misere = config().variant == Variant::Misere;
        return winFor(misere ? opponentOf(record.player) : record.player);
    }
    if (isInfinity()) {
        // pliesPlayed() does not include the move being applied yet.
        return pliesPlayed() + 1 >= INFINITY_PLY_LIMIT ? Outcome::Draw : Outcome::InProgress;
    }
    return board_.isFull() ? Outcome::Draw : Outcome::InProgress;
}

void LineGame::doRevert(const Record& record) {
    board_.set(record.move.row, record.move.col, EMPTY);
    if (isInfinity()) {
        std::deque<Move>& marks = marksOf(record.player);
        marks.pop_back();
        if (record.erased.isValid()) {
            marks.push_front(record.erased);
            board_.set(record.erased.row, record.erased.col, record.player);
        }
    }
}

std::vector<Move> LineGame::winningCells() const {
    if (outcome() != Outcome::XWins && outcome() != Outcome::OWins) return std::vector<Move>();
    return board_.lineThrough(lastMove().row, lastMove().col);
}

Move LineGame::expiringMark() const {
    if (!isInfinity() || isOver()) return Move();
    const std::deque<Move>& marks = marksOf(toMove());
    return static_cast<int>(marks.size()) == config().winLength ? marks.front() : Move();
}

bool LineGame::searchIsExhaustive() const {
    return board_.size() < NEIGHBOUR_ONLY_SIZE || config().variant == Variant::Misere;
}

std::vector<Move> LineGame::searchMoves() const {
    if (searchIsExhaustive()) return legalMoves();

    std::vector<Move> nearby;
    for (int row = 0; row < board_.size(); ++row) {
        for (int col = 0; col < board_.size(); ++col) {
            if (board_.at(row, col) != EMPTY) continue;
            bool close = false;
            for (int r = row - 2; r <= row + 2 && !close; ++r) {
                for (int c = col - 2; c <= col + 2 && !close; ++c) {
                    close = board_.isInside(r, c) && board_.at(r, c) != EMPTY;
                }
            }
            if (close) nearby.push_back(Move(row, col));
        }
    }
    if (nearby.empty()) {
        if (board_.filled() == 0) {
            nearby.push_back(Move(board_.size() / 2, board_.size() / 2));
        } else {
            return legalMoves();
        }
    }
    return nearby;
}

int LineGame::evaluate() const {
    const int n = board_.size();
    const int k = board_.winLength();
    int score = 0;
    for (int row = 0; row < n; ++row) {
        for (int col = 0; col < n; ++col) {
            for (const auto& d : DIRECTIONS) {
                if (!board_.isInside(row + d[0] * (k - 1), col + d[1] * (k - 1))) continue;
                int xCount = 0;
                int oCount = 0;
                for (int i = 0; i < k; ++i) {
                    const char cell = board_.at(row + d[0] * i, col + d[1] * i);
                    if (cell == PLAYER_X) ++xCount;
                    if (cell == PLAYER_O) ++oCount;
                }
                // A window holding both colours can never become a line.
                if (oCount == 0) score += WINDOW_VALUE[xCount];
                if (xCount == 0) score -= WINDOW_VALUE[oCount];
            }
        }
    }
    return config().variant == Variant::Misere ? -score : score;
}

std::uint64_t LineGame::hash() const {
    std::uint64_t key = board_.hash();
    if (isInfinity()) {
        // Same marks in a different order is a different position here.
        std::uint64_t slot = 1;
        for (const std::deque<Move>* marks : {&marksX_, &marksO_}) {
            for (const Move& m : *marks) {
                key ^= mixBits(0x10000 + slot * 1024 + m.row * 16 + m.col);
                ++slot;
            }
            slot = 32;
        }
    }
    return toMove() == PLAYER_X ? key : key ^ 0xD6E8FEB86659FD93ULL;
}

int LineGame::maxPliesLeft() const {
    if (isInfinity()) return INFINITY_PLY_LIMIT - pliesPlayed();
    return board_.size() * board_.size() - board_.filled();
}
