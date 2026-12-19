#pragma once

#include "Board.h"
#include "GameState.h"

// Nine small boards plus one "meta" board recording who won each of them.
// Moves use 9x9 grid coordinates; the small board falls out of the division.
class UltimateGame : public GameState {
public:
    UltimateGame();

    std::unique_ptr<GameState> clone() const override;
    int gridSize() const override { return 9; }
    char cellAt(int row, int col) const override;
    bool isLegal(const Move& move) const override;
    std::vector<Move> winningCells() const override;

    int evaluate() const override;
    std::uint64_t hash() const override;
    int maxPliesLeft() const override;
    int tacticalValue(const Move& move) const override;

    static int boardIndex(const Move& move) { return (move.row / 3) * 3 + move.col / 3; }
    char boardOwner(int index) const { return meta_.at(index / 3, index % 3); }
    int forcedBoard() const { return forcedBoard_; }  // -1 means any open board.
    bool isBoardPlayable(int index) const;

protected:
    Outcome doApply(Record& record) override;
    void doRevert(const Record& record) override;

private:
    std::vector<Board> small_;
    Board meta_;
    int forcedBoard_;
};
