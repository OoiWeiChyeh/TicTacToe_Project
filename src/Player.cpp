#include "Player.h"

#include "AIPlayer.h"
#include "ConsoleUI.h"

std::unique_ptr<Player> Player::create(const std::string& kind, const std::string& name) {
    if (kind == "human") return std::unique_ptr<Player>(new HumanPlayer(name));
    for (Difficulty d : {Difficulty::Easy, Difficulty::Medium, Difficulty::Hard}) {
        if (kind == AIPlayer::kindOf(d)) {
            return std::unique_ptr<Player>(new AIPlayer(d, AIPlayer::freshSeed()));
        }
    }
    return std::unique_ptr<Player>();
}

Action HumanPlayer::nextAction(const GameState& state, ConsoleUI& ui) {
    return ui.askAction(state, name());
}
