#pragma once

#include <deque>

#include "Board.h"
#include "GameState.h"

// Classic, Misere and Infinity share one board and one "K in a row" test. They
// differ in who a finished line rewards and in whether old marks vanish.
class LineGame : public GameState {
public:
    // Infinity could go on forever between careful players, so it is capped.
    static const int INFINITY_PLY_LIMIT = 100;

    explicit LineGame(const GameConfig& config);

    std::unique_ptr<GameState> clone() const override;
    int gridSize() const override { return board_.size(); }
    char cellAt(int row, int col) const override { return board_.at(row, col); }
    bool isLegal(const Move& move) const override;
    std::vector<Move> winningCells() const override;

    std::vector<Move> searchMoves() const override;
    bool searchIsExhaustive() const override;
    int evaluate() const override;
    std::uint64_t hash() const override;
    int maxPliesLeft() const override;

    // Infinity: the mark the side to move loses on its next turn, if any.
    Move expiringMark() const;

protected:
    Outcome doApply(Record& record) override;
    void doRevert(const Record& record) override;

private:
    Board board_;
    // The rule is first in, first out. std::queue was the obvious choice, but
    // undo has to put the oldest mark back at the front, which needs a deque.
    std::deque<Move> marksX_;
    std::deque<Move> marksO_;

    bool isInfinity() const { return config().variant == Variant::Infinity; }
    std::deque<Move>& marksOf(char player) { return player == PLAYER_X ? marksX_ : marksO_; }
    const std::deque<Move>& marksOf(char player) const {
        return player == PLAYER_X ? marksX_ : marksO_;
    }
};
