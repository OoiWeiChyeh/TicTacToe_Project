#pragma once

#include <memory>
#include <string>

#include "GameState.h"

class ConsoleUI;

// What a player wants to do this turn. Humans can ask for more than a move.
struct Action {
    enum class Type { Move, Undo, Redo, Hint, Save, Help, Quit };
    Type type;
    Move move;

    explicit Action(Type t) : type(t) {}
    explicit Action(const Move& m) : type(Type::Move), move(m) {}
};

class Player {
public:
    explicit Player(const std::string& name) : name_(name) {}
    virtual ~Player() {}

    const std::string& name() const { return name_; }
    virtual bool isHuman() const = 0;
    virtual std::string kind() const = 0;  // Stored in save files.
    virtual Action nextAction(const GameState& state, ConsoleUI& ui) = 0;

    // Rebuilds a player from a save file. Returns null for an unknown kind.
    static std::unique_ptr<Player> create(const std::string& kind, const std::string& name);

private:
    std::string name_;
};

class HumanPlayer : public Player {
public:
    explicit HumanPlayer(const std::string& name) : Player(name) {}
    bool isHuman() const override { return true; }
    std::string kind() const override { return "human"; }
    Action nextAction(const GameState& state, ConsoleUI& ui) override;
};
