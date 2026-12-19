#pragma once

#include <cstdint>
#include <memory>
#include <stack>
#include <vector>

#include "Types.h"

// Base class for every variant. It owns turn order, the result and the
// undo/redo stacks. Subclasses only describe how a move changes the board.
// Nothing here prints or reads input, so tests and the AI can use it directly.
class GameState {
public:
    virtual ~GameState() {}

    static std::unique_ptr<GameState> create(const GameConfig& config);
    virtual std::unique_ptr<GameState> clone() const = 0;

    const GameConfig& config() const { return config_; }
    char toMove() const { return toMove_; }
    Outcome outcome() const { return outcome_; }
    bool isOver() const { return outcome_ != Outcome::InProgress; }
    int pliesPlayed() const { return static_cast<int>(history_.size()); }
    std::vector<Move> moveList() const;  // Oldest first.
    Move lastMove() const;

    // Player-facing moves. play() refuses illegal moves and clears redo.
    bool play(const Move& move);
    bool undo();
    bool redo();
    bool canUndo() const { return !history_.empty(); }
    bool canRedo() const { return !redo_.empty(); }

    // Raw make/unmake for the search. The move must already be legal.
    void apply(const Move& move);
    void revert();

    virtual int gridSize() const = 0;
    virtual char cellAt(int row, int col) const = 0;
    virtual bool isLegal(const Move& move) const = 0;
    std::vector<Move> legalMoves() const;
    virtual std::vector<Move> winningCells() const = 0;

    // Hooks for the search.
    virtual std::vector<Move> searchMoves() const { return legalMoves(); }
    virtual bool searchIsExhaustive() const { return true; }
    virtual int evaluate() const = 0;  // Positive favours X.
    virtual std::uint64_t hash() const = 0;
    virtual int maxPliesLeft() const = 0;
    virtual int tacticalValue(const Move&) const { return 0; }

protected:
    struct Record {
        Move move;
        char player;
        Move erased;      // Infinity: the mark that disappeared, if any.
        int forcedBoard;  // Ultimate: the board constraint before this move.
        Record() : player(EMPTY), forcedBoard(-1) {}
    };

    explicit GameState(const GameConfig& config);

    // Returns the outcome after the move. doRevert must undo it exactly.
    virtual Outcome doApply(Record& record) = 0;
    virtual void doRevert(const Record& record) = 0;

private:
    GameConfig config_;
    char toMove_;
    Outcome outcome_;
    std::stack<Record> history_;
    std::stack<Move> redo_;
};
