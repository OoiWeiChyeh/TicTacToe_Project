#include "SaveGame.h"

#include <cstdint>
#include <map>
#include <sstream>
#include <utility>

#include "TextUtil.h"

namespace {
const char* const HEADER = "TICTACTOE-SAVE 1";
const std::size_t MAX_SAVE_BYTES = 8192;
const int MAX_SCORE = 999999;

// FNV-1a. This catches a damaged or casually edited file. It does not stop
// somebody determined, because anyone can recompute it. A keyed HMAC would not
// help much either, since the key would have to ship inside the program.
std::string checksum(const std::string& content) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (char c : content) {
        hash ^= static_cast<unsigned char>(c);
        hash *= 1099511628211ULL;
    }
    std::ostringstream out;
    out << std::hex << hash;
    return out.str();
}

bool parseVariant(const std::string& value, Variant& variant) {
    for (Variant v : {Variant::Classic, Variant::Misere, Variant::Infinity, Variant::Ultimate}) {
        if (value == variantName(v)) {
            variant = v;
            return true;
        }
    }
    return false;
}

bool validKind(const std::string& kind) {
    return kind == "human" || kind == "ai-easy" || kind == "ai-medium" || kind == "ai-hard";
}

bool fail(std::string& error, const std::string& reason) {
    error = reason;
    return false;
}
}  // namespace

namespace savegame {

std::string slotPath(int slot) {
    return "save_slot" + std::to_string(slot) + ".txt";
}

std::string serialise(const SavedMatch& match) {
    std::ostringstream out;
    out << HEADER << "\n"
        << "variant=" << variantName(match.config.variant) << "\n"
        << "size=" << match.config.size << "\n"
        << "win=" << match.config.winLength << "\n"
        << "kindX=" << match.kindX << "\n"
        << "nameX=" << match.nameX << "\n"
        << "kindO=" << match.kindO << "\n"
        << "nameO=" << match.nameO << "\n"
        << "scoreX=" << match.score.xWins << "\n"
        << "scoreO=" << match.score.oWins << "\n"
        << "draws=" << match.score.draws << "\n"
        << "assisted=" << (match.assisted ? 1 : 0) << "\n"
        << "moves=";
    for (const Move& move : match.state->moveList()) out << move.row << move.col << ";";
    out << "\n";
    const std::string body = out.str();
    return body + "checksum=" + checksum(body) + "\n";
}

bool parse(const std::string& content, SavedMatch& match, std::string& error) {
    const std::size_t mark = content.rfind("checksum=");
    if (mark == std::string::npos) return fail(error, "the checksum is missing");
    if (text::trim(content.substr(mark + 9)) != checksum(content.substr(0, mark))) {
        return fail(error, "the checksum does not match, so the file was changed or damaged");
    }

    std::istringstream lines(content.substr(0, mark));
    std::string line;
    if (!std::getline(lines, line) || line != HEADER) {
        return fail(error, "this is not a version 1 save file");
    }
    std::map<std::string, std::string> fields;
    while (std::getline(lines, line)) {
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos) return fail(error, "a line is malformed");
        if (!fields.insert(std::make_pair(line.substr(0, equals), line.substr(equals + 1))).second) {
            return fail(error, "a field appears twice");
        }
    }
    const char* const required[] = {"variant", "size",   "win",    "kindX", "nameX",    "kindO",
                                    "nameO",   "scoreX", "scoreO", "draws", "assisted", "moves"};
    for (const char* name : required) {
        if (!fields.count(name)) return fail(error, std::string("missing field ") + name);
    }

    SavedMatch loaded;
    int assisted = 0;
    if (!parseVariant(fields["variant"], loaded.config.variant) ||
        !text::parseInt(fields["size"], 1, 99, loaded.config.size) ||
        !text::parseInt(fields["win"], 1, 99, loaded.config.winLength) ||
        !loaded.config.isValid()) {
        return fail(error, "the board settings are not valid");
    }
    if (!text::parseInt(fields["scoreX"], 0, MAX_SCORE, loaded.score.xWins) ||
        !text::parseInt(fields["scoreO"], 0, MAX_SCORE, loaded.score.oWins) ||
        !text::parseInt(fields["draws"], 0, MAX_SCORE, loaded.score.draws) ||
        !text::parseInt(fields["assisted"], 0, 1, assisted)) {
        return fail(error, "a score is not valid");
    }
    loaded.assisted = assisted == 1;
    loaded.kindX = fields["kindX"];
    loaded.kindO = fields["kindO"];
    loaded.nameX = fields["nameX"];
    loaded.nameO = fields["nameO"];
    if (!validKind(loaded.kindX) || !validKind(loaded.kindO)) {
        return fail(error, "a player type is not valid");
    }
    if ((loaded.kindX == "human" && !text::nameProblem(loaded.nameX).empty()) ||
        (loaded.kindO == "human" && !text::nameProblem(loaded.nameO).empty())) {
        return fail(error, "a player name is not valid");
    }

    loaded.state = GameState::create(loaded.config);
    const std::string& moves = fields["moves"];
    if (moves.size() % 3 != 0) return fail(error, "the move list is malformed");
    for (std::size_t i = 0; i < moves.size(); i += 3) {
        int row = 0;
        int col = 0;
        if (!text::parseInt(moves.substr(i, 1), 0, 8, row) ||
            !text::parseInt(moves.substr(i + 1, 1), 0, 8, col) || moves[i + 2] != ';') {
            return fail(error, "the move list is malformed");
        }
        if (!loaded.state->play(Move(row, col))) return fail(error, "it contains an illegal move");
    }
    if (loaded.state->isOver()) return fail(error, "that game has already finished");

    match = std::move(loaded);
    return true;
}

bool save(const std::string& path, const SavedMatch& match) {
    return text::writeFileAtomically(path, serialise(match));
}

bool load(const std::string& path, SavedMatch& match, std::string& error) {
    std::string content;
    if (!text::readSmallFile(path, MAX_SAVE_BYTES, content)) {
        return fail(error, "the slot is empty, unreadable or too large");
    }
    return parse(content, match, error);
}

}  // namespace savegame
