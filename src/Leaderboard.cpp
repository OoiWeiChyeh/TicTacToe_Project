#include "Leaderboard.h"

#include <algorithm>
#include <sstream>

#include "TextUtil.h"

namespace {
const int MAX_COUNT = 999999;
const std::size_t MAX_FILE_BYTES = 1024 * 1024;
}  // namespace

bool Leaderboard::parseLine(const std::string& line, PlayerRecord& record) {
    const char separator = line.find(',') != std::string::npos ? ',' : ' ';
    std::string rest = text::trim(line);
    int numbers[3];
    // Work from the right, because a name may itself contain spaces.
    for (int i = 2; i >= 0; --i) {
        const std::size_t cut = rest.rfind(separator);
        if (cut == std::string::npos) return false;
        if (!text::parseInt(text::trim(rest.substr(cut + 1)), 0, MAX_COUNT, numbers[i])) return false;
        rest = text::trim(rest.substr(0, cut));
    }
    if (!text::nameProblem(rest).empty()) return false;
    record.name = rest;
    record.wins = numbers[0];
    record.losses = numbers[1];
    record.draws = numbers[2];
    return true;
}

void Leaderboard::load() {
    records_.clear();
    skipped_ = 0;
    std::string content;
    if (!text::readSmallFile(path_, MAX_FILE_BYTES, content)) return;
    std::istringstream lines(content);
    std::string line;
    while (std::getline(lines, line)) {
        if (text::trim(line).empty()) continue;
        PlayerRecord record;
        if (parseLine(line, record)) {
            records_[record.name] = record;
        } else {
            ++skipped_;
        }
    }
}

bool Leaderboard::save() const {
    std::ostringstream out;
    for (const auto& entry : records_) {
        const PlayerRecord& r = entry.second;
        out << r.name << "," << r.wins << "," << r.losses << "," << r.draws << "\n";
    }
    return text::writeFileAtomically(path_, out.str());
}

bool Leaderboard::record(const std::string& name, Result result) {
    PlayerRecord& r = records_[name];
    r.name = name;
    int& counter = result == Result::Win ? r.wins : result == Result::Loss ? r.losses : r.draws;
    if (counter < MAX_COUNT) ++counter;
    return save();
}

bool Leaderboard::reset() {
    records_.clear();
    skipped_ = 0;
    return save();
}

std::vector<PlayerRecord> Leaderboard::ranking() const {
    std::vector<PlayerRecord> rows;
    for (const auto& entry : records_) rows.push_back(entry.second);
    std::stable_sort(rows.begin(), rows.end(), [](const PlayerRecord& a, const PlayerRecord& b) {
        if (a.wins != b.wins) return a.wins > b.wins;
        return a.winRate() > b.winRate();
    });
    return rows;
}
