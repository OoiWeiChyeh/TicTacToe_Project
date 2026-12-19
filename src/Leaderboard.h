#pragma once

#include <map>
#include <string>
#include <vector>

struct PlayerRecord {
    std::string name;
    int wins;
    int losses;
    int draws;

    PlayerRecord() : wins(0), losses(0), draws(0) {}
    int total() const { return wins + losses + draws; }
    double winRate() const { return total() > 0 ? wins * 100.0 / total() : 0.0; }
};

enum class Result { Win, Loss, Draw };

class Leaderboard {
public:
    explicit Leaderboard(const std::string& path) : path_(path), skipped_(0) {}

    // Unreadable lines are skipped and counted rather than crashing the game.
    void load();
    bool save() const;
    bool record(const std::string& name, Result result);
    bool reset();

    std::vector<PlayerRecord> ranking() const;
    int skippedLines() const { return skipped_; }

    // Accepts "name,1,2,3" and the older "name 1 2 3".
    static bool parseLine(const std::string& line, PlayerRecord& record);

private:
    std::string path_;
    int skipped_;
    std::map<std::string, PlayerRecord> records_;
};
