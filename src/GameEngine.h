#pragma once

#include <memory>
#include <set>
#include <string>

#include "ConsoleUI.h"
#include "Leaderboard.h"
#include "Player.h"
#include "SaveGame.h"

// Runs the menus and the turn loop. Rules, search, storage and drawing all
// live elsewhere; this class only connects them.
class GameEngine {
public:
    GameEngine(ConsoleUI& ui, const std::string& leaderboardPath);
    void run();
    void runBenchmark() const;

private:
    enum class Mode { HumanVsHuman, HumanVsAI, AIVsAI };

    struct Match {
        std::unique_ptr<GameState> state;
        std::unique_ptr<Player> playerX;
        std::unique_ptr<Player> playerO;
        SessionScore score;
        bool assisted;  // A hint, or an undo against the AI, was used.
        std::set<int> slots;  // Slots holding this game, cleared when it ends.

        Match() : assisted(false) {}
        Player& current() const { return state->toMove() == PLAYER_X ? *playerX : *playerO; }
        bool hasAI() const { return !playerX->isHuman() || !playerO->isHuman(); }
        bool hasHuman() const { return playerX->isHuman() || playerO->isHuman(); }
    };

    ConsoleUI& ui_;
    Leaderboard leaderboard_;
    std::string lastNameX_;
    std::string lastNameO_;

    void startNewMatch(Mode mode);
    GameConfig askConfig() const;
    std::unique_ptr<Player> askAI(const std::string& prompt) const;

    void playMatch(Match& match);
    bool playOneGame(Match& match);  // False when the player quits.
    void drawScreen(const Match& match, const std::string& note, const Move& hint = Move()) const;
    std::string undoTurn(Match& match) const;
    std::string redoTurn(Match& match) const;
    std::string saveMatch(Match& match) const;
    void finishGame(Match& match);
    void replay(const GameState& finished) const;

    void loadMatch();
    void showLeaderboard();
    void showHelp() const;
    void showCommands() const;
};
