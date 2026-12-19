#pragma once

#include <memory>
#include <string>

#include "GameState.h"

struct SessionScore {
    int xWins;
    int oWins;
    int draws;
    SessionScore() : xWins(0), oWins(0), draws(0) {}
};

// Everything needed to resume a match. The board is stored as a move list.
struct SavedMatch {
    GameConfig config;
    std::string kindX, kindO;
    std::string nameX, nameO;
    SessionScore score;
    bool assisted;
    std::unique_ptr<GameState> state;

    SavedMatch() : assisted(false) {}
};

namespace savegame {

const int SLOT_COUNT = 3;

// The path is built from a slot number, never from typed text, so there is no
// way to steer a save outside the game folder.
std::string slotPath(int slot);

std::string serialise(const SavedMatch& match);

// Rebuilds the match by replaying every move through the real rules. Returns
// false and fills error if anything at all looks wrong.
bool parse(const std::string& content, SavedMatch& match, std::string& error);

bool save(const std::string& path, const SavedMatch& match);
bool load(const std::string& path, SavedMatch& match, std::string& error);

}  // namespace savegame
