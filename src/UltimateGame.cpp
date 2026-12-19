#include "UltimateGame.h"

namespace {
const int LINES[8][3] = {{0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {0, 3, 6},
                         {1, 4, 7}, {2, 5, 8}, {0, 4, 8}, {2, 4, 6}};
// The centre sits on four lines, a corner on three and an edge on two.
const int POSITION_VALUE[9] = {3, 2, 3, 2, 4, 2, 3, 2, 3};

// Scores the eight lines of a 3x3 board using the weight for 1 and 2 in a row.
int scoreLines(const Board& board, int one, int two) {
    int score = 0;
    for (const auto& line : LINES) {
        int xCount = 0;
        int oCount = 0;
        bool dead = false;
        for (int cell : line) {
            const char mark = board.at(cell / 3, cell % 3);
            if (mark == PLAYER_X) ++xCount;
            if (mark == PLAYER_O) ++oCount;
            if (mark == DRAWN) dead = true;
        }
        if (dead || (xCount > 0 && oCount > 0)) continue;
        const int count = xCount + oCount;
        const int value = count == 2 ? two : (count == 1 ? one : 0);
        score += xCount > 0 ? value : -value;
    }
    return score;
}
}  // namespace

UltimateGame::UltimateGame()
    : GameState(GameConfig(Variant::Ultimate, 3, 3)),
      small_(9, Board(3, 3)),
      meta_(3, 3),
      forcedBoard_(-1) {}

std::unique_ptr<GameState> UltimateGame::clone() const {
    return std::unique_ptr<GameState>(new UltimateGame(*this));
}

char UltimateGame::cellAt(int row, int col) const {
    return small_.at(boardIndex(Move(row, col))).at(row % 3, col % 3);
}

bool UltimateGame::isBoardPlayable(int index) const {
    return !isOver() && boardOwner(index) == EMPTY &&
           (forcedBoard_ == -1 || forcedBoard_ == index);
}

bool UltimateGame::isLegal(const Move& move) const {
    if (move.row < 0 || move.row >= 9 || move.col < 0 || move.col >= 9) return false;
    return isBoardPlayable(boardIndex(move)) && cellAt(move.row, move.col) == EMPTY;
}

Outcome UltimateGame::doApply(Record& record) {
    const int index = boardIndex(record.move);
    const int cellRow = record.move.row % 3;
    const int cellCol = record.move.col % 3;
    Board& board = small_[index];

    record.forcedBoard = forcedBoard_;
    board.set(cellRow, cellCol, record.player);

    if (board.hasLineThrough(cellRow, cellCol)) {
        meta_.set(index / 3, index % 3, record.player);
    } else if (board.isFull()) {
        meta_.set(index / 3, index % 3, DRAWN);
    }

    // The chosen cell decides the next board, unless that board is finished.
    const int target = cellRow * 3 + cellCol;
    forcedBoard_ = boardOwner(target) == EMPTY ? target : -1;

    if (boardOwner(index) == record.player && meta_.hasLineThrough(index / 3, index % 3)) {
        return winFor(record.player);
    }
    return meta_.isFull() ? Outcome::Draw : Outcome::InProgress;
}

void UltimateGame::doRevert(const Record& record) {
    const int index = boardIndex(record.move);
    small_[index].set(record.move.row % 3, record.move.col % 3, EMPTY);
    meta_.set(index / 3, index % 3, EMPTY);  // It was open before this move.
    forcedBoard_ = record.forcedBoard;
}

std::vector<Move> UltimateGame::winningCells() const {
    std::vector<Move> cells;
    if (outcome() != Outcome::XWins && outcome() != Outcome::OWins) return cells;
    const char winner = outcome() == Outcome::XWins ? PLAYER_X : PLAYER_O;
    const int index = boardIndex(lastMove());
    for (const Move& big : meta_.lineThrough(index / 3, index % 3)) {
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                const Move cell(big.row * 3 + r, big.col * 3 + c);
                if (cellAt(cell.row, cell.col) == winner) cells.push_back(cell);
            }
        }
    }
    return cells;
}

int UltimateGame::evaluate() const {
    int score = scoreLines(meta_, 60, 400);
    for (int i = 0; i < 9; ++i) {
        const char owner = boardOwner(i);
        if (owner == PLAYER_X) {
            score += 40 * POSITION_VALUE[i];
        } else if (owner == PLAYER_O) {
            score -= 40 * POSITION_VALUE[i];
        } else if (owner == EMPTY) {
            score += POSITION_VALUE[i] * scoreLines(small_[i], 1, 5);
        }
    }
    return score;
}

std::uint64_t UltimateGame::hash() const {
    std::uint64_t key = mixBits(0x20000 + forcedBoard_ + 1);
    for (int i = 0; i < 9; ++i) {
        key ^= mixBits(small_[i].hash() + static_cast<std::uint64_t>(i) * 0x9E3779B97F4A7C15ULL);
    }
    return toMove() == PLAYER_X ? key : key ^ 0xD6E8FEB86659FD93ULL;
}

int UltimateGame::maxPliesLeft() const {
    int open = 0;
    for (int i = 0; i < 9; ++i) {
        if (boardOwner(i) == EMPTY) open += 9 - small_[i].filled();
    }
    return open;
}

int UltimateGame::tacticalValue(const Move& move) const {
    Board board = small_.at(boardIndex(move));
    board.set(move.row % 3, move.col % 3, toMove());
    return board.hasLineThrough(move.row % 3, move.col % 3) ? 1 : 0;
}
