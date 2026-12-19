// A small test runner with no framework, so the project builds with nothing but
// a C++11 compiler. Run it with: make test
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <string>

#include "AIPlayer.h"
#include "Board.h"
#include "ConsoleUI.h"
#include "Leaderboard.h"
#include "LineGame.h"
#include "SaveGame.h"
#include "TextUtil.h"
#include "UltimateGame.h"

namespace {
int checks = 0;
int failures = 0;

#define CHECK(condition)                                                          \
    do {                                                                          \
        ++checks;                                                                 \
        if (!(condition)) {                                                       \
            ++failures;                                                           \
            std::cout << "  FAILED line " << __LINE__ << ": " #condition << "\n"; \
        }                                                                         \
    } while (0)

// Plays digits in pairs: "00 11 02 " means (0,0), (1,1), (0,2).
bool playAll(GameState& state, const std::string& moves) {
    for (std::size_t i = 0; i + 1 < moves.size(); i += 3) {
        if (!state.play(Move(moves[i] - '0', moves[i + 1] - '0'))) return false;
    }
    return true;
}

std::unique_ptr<GameState> game(Variant variant, int size, int win) {
    return GameState::create(GameConfig(variant, size, win));
}

std::string snapshot(const GameState& state) {
    std::string text(1, state.toMove());
    for (int r = 0; r < state.gridSize(); ++r) {
        for (int c = 0; c < state.gridSize(); ++c) text += state.cellAt(r, c);
    }
    return text;
}

// Every possible line on every supported board, in all four directions.
void testLineDetection() {
    const int directions[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    for (int n = 3; n <= 9; ++n) {
        for (int k = 3; k <= n; ++k) {
            for (int r = 0; r < n; ++r) {
                for (int c = 0; c < n; ++c) {
                    for (const auto& d : directions) {
                        Board board(n, k);
                        if (!board.isInside(r + d[0] * (k - 1), c + d[1] * (k - 1))) continue;
                        for (int i = 0; i < k - 1; ++i) {
                            board.set(r + d[0] * i, c + d[1] * i, PLAYER_X);
                        }
                        CHECK(!board.hasLineThrough(r, c));
                        board.set(r + d[0] * (k - 1), c + d[1] * (k - 1), PLAYER_X);
                        CHECK(board.hasLineThrough(r, c));
                        CHECK(static_cast<int>(board.lineThrough(r, c).size()) == k);
                    }
                }
            }
        }
    }
}

void testVariants() {
    auto classic = game(Variant::Classic, 3, 3);
    CHECK(playAll(*classic, "00 10 01 11 02 "));
    CHECK(classic->outcome() == Outcome::XWins);
    CHECK(!classic->play(Move(2, 2)));
    CHECK(classic->winningCells().size() == 3);

    auto draw = game(Variant::Classic, 3, 3);
    CHECK(playAll(*draw, "00 01 02 11 10 12 21 20 22 "));
    CHECK(draw->outcome() == Outcome::Draw);

    auto misere = game(Variant::Misere, 3, 3);
    CHECK(playAll(*misere, "00 10 01 11 02 "));
    CHECK(misere->outcome() == Outcome::OWins);

    auto infinity = game(Variant::Infinity, 3, 3);
    CHECK(playAll(*infinity, "00 01 02 10 11 20 "));
    const LineGame& line = dynamic_cast<const LineGame&>(*infinity);
    CHECK(line.expiringMark() == Move(0, 0));
    CHECK(!infinity->play(Move(0, 0)));  // Still occupied while choosing.
    CHECK(infinity->play(Move(2, 1)));
    CHECK(infinity->cellAt(0, 0) == EMPTY);
    CHECK(infinity->undo());
    CHECK(infinity->cellAt(0, 0) == PLAYER_X);
    CHECK(line.expiringMark() == Move(0, 0));

    CHECK(!GameConfig(Variant::Classic, 2, 2).isValid());
    CHECK(!GameConfig(Variant::Classic, 4, 5).isValid());
    CHECK(!GameConfig(Variant::Classic, 10, 5).isValid());
}

void testUltimateRules() {
    UltimateGame ultimate;
    CHECK(ultimate.play(Move(4, 4)));  // Centre cell keeps O in the centre board.
    CHECK(ultimate.forcedBoard() == 4);
    CHECK(!ultimate.play(Move(0, 0)));
    CHECK(ultimate.play(Move(3, 3)));  // Top-left cell sends X to board 0.
    CHECK(ultimate.forcedBoard() == 0);
    CHECK(ultimate.undo());
    CHECK(ultimate.forcedBoard() == 4);

    // O wins board 0 along its middle row, then X sends O back to it.
    UltimateGame won;
    CHECK(playAll(won, "00 11 33 22 66 10 30 12 36 "));
    CHECK(won.boardOwner(0) == PLAYER_O);
    CHECK(won.forcedBoard() == -1);       // A finished board means a free choice,
    CHECK(!won.isLegal(Move(0, 1)));      // but never inside that board.
    CHECK(won.isLegal(Move(8, 8)));
    CHECK(!won.isOver());
}

// Random games: undo and redo must restore everything exactly.
void testUndoRedo() {
    std::mt19937 random(7);
    const GameConfig configs[] = {
        GameConfig(Variant::Classic, 5, 4), GameConfig(Variant::Misere, 4, 3),
        GameConfig(Variant::Infinity, 3, 3), GameConfig(Variant::Ultimate, 3, 3)};
    for (const GameConfig& config : configs) {
        for (int round = 0; round < 50; ++round) {
            auto state = GameState::create(config);
            std::vector<std::string> views(1, snapshot(*state));
            std::vector<std::uint64_t> hashes(1, state->hash());
            while (!state->isOver()) {
                const std::vector<Move> moves = state->legalMoves();
                CHECK(state->play(moves[random() % moves.size()]));
                views.push_back(snapshot(*state));
                hashes.push_back(state->hash());
            }
            const Outcome result = state->outcome();
            for (std::size_t i = views.size() - 1; i-- > 0;) {
                CHECK(state->undo());
                CHECK(snapshot(*state) == views[i] && state->hash() == hashes[i]);
            }
            CHECK(!state->undo());
            while (state->redo()) {
            }
            CHECK(snapshot(*state) == views.back() && state->outcome() == result);
        }
    }
    auto state = game(Variant::Classic, 3, 3);
    playAll(*state, "00 11 ");
    state->undo();
    state->play(Move(2, 2));
    CHECK(!state->canRedo());  // A new move throws away the old future.
}

// A deliberately simple solver, kept separate from Search so the two can be
// compared. Returns +1, 0 or -1 for the side to move.
int trueValue(GameState& state, std::map<std::string, int>& memo) {
    if (state.isOver()) {
        if (state.outcome() == Outcome::Draw) return 0;
        return state.outcome() == winFor(state.toMove()) ? 1 : -1;
    }
    const std::string key = snapshot(state);
    const auto found = memo.find(key);
    if (found != memo.end()) return found->second;
    int best = -1;
    for (const Move& move : state.legalMoves()) {
        state.apply(move);
        best = std::max(best, -trueValue(state, memo));
        state.revert();
    }
    memo[key] = best;
    return best;
}

// Visits every reachable position. In each one the Hard AI must pick a move
// that keeps the true value. If it never gives value away, it can never lose a
// game that was not already lost, whatever the opponent does.
void checkPerfect(GameState& state, AIPlayer& ai, std::map<std::string, int>& memo,
                  std::set<std::string>& seen) {
    if (state.isOver() || !seen.insert(snapshot(state)).second) return;
    const int value = trueValue(state, memo);
    const Move choice = ai.chooseMove(state);
    CHECK(state.isLegal(choice));
    state.apply(choice);
    CHECK(-trueValue(state, memo) == value);
    state.revert();
    for (const Move& move : state.legalMoves()) {
        state.apply(move);
        checkPerfect(state, ai, memo, seen);
        state.revert();
    }
}

void testHardIsPerfect() {
    for (Variant variant : {Variant::Classic, Variant::Misere}) {
        auto state = game(variant, 3, 3);
        std::map<std::string, int> memo;
        CHECK(trueValue(*state, memo) == 0);
        for (std::uint32_t seed = 1; seed <= 3; ++seed) {
            AIPlayer ai(Difficulty::Hard, seed);
            std::set<std::string> seen;
            checkPerfect(*state, ai, memo, seen);
            if (seed == 1) {
                std::cout << "  " << variantName(variant) << ": " << seen.size()
                          << " positions checked\n";
            }
        }
    }
}

void testSearchFindings() {
    // Forced first-player wins, which limit what "unbeatable" can mean.
    const struct {
        GameConfig config;
        int plies;
    } wins[] = {{GameConfig(Variant::Classic, 4, 3), 5},
                {GameConfig(Variant::Classic, 5, 3), 5},
                {GameConfig(Variant::Infinity, 3, 3), 13}};
    for (const auto& item : wins) {
        Search search(1);
        const SearchResult result =
            search.findBestMove(*GameState::create(item.config), SearchLimits());
        CHECK(result.solved && result.score == Search::WIN_SCORE - item.plies);
    }

    // Pruning must change the cost and never the answer.
    std::uint64_t nodes[2];
    for (int pruning = 0; pruning < 2; ++pruning) {
        SearchLimits limits;
        limits.alphaBeta = pruning == 1;
        limits.useTable = false;
        limits.iterative = false;
        Search search(1);
        const SearchResult result = search.findBestMove(*game(Variant::Classic, 3, 3), limits);
        CHECK(result.score == 0);
        nodes[pruning] = result.nodes;
    }
    CHECK(nodes[0] == 549945);  // The whole 3x3 game tree, not counting the root.
    CHECK(nodes[1] < nodes[0] / 10);

    // A tight time limit still has to return something legal.
    for (Variant variant : {Variant::Classic, Variant::Ultimate}) {
        auto state = variant == Variant::Ultimate ? game(variant, 3, 3) : game(variant, 9, 5);
        SearchLimits limits;
        limits.timeMs = 1;
        Search search(1);
        CHECK(state->isLegal(search.findBestMove(*state, limits).move));
    }
}

void testMedium() {
    for (std::uint32_t seed = 0; seed < 20; ++seed) {
        AIPlayer ai(Difficulty::Medium, seed);
        auto win = game(Variant::Classic, 3, 3);
        playAll(*win, "00 10 01 11 ");
        CHECK(ai.chooseMove(*win) == Move(0, 2));
        auto block = game(Variant::Classic, 3, 3);
        playAll(*block, "00 11 01 ");
        CHECK(ai.chooseMove(*block) == Move(0, 2));
        auto avoid = game(Variant::Misere, 3, 3);
        playAll(*avoid, "00 10 01 22 ");
        CHECK(ai.chooseMove(*avoid) != Move(0, 2));
    }
}

SavedMatch sampleSave() {
    SavedMatch match;
    match.config = GameConfig(Variant::Infinity, 3, 3);
    match.kindX = "human";
    match.nameX = "Wei Chyeh";
    match.kindO = "ai-hard";
    match.nameO = "AI (Hard)";
    match.score.xWins = 2;
    match.assisted = true;
    match.state = GameState::create(match.config);
    playAll(*match.state, "00 01 02 10 11 20 21 ");
    return match;
}

// Edits a valid save and repairs the checksum, as a real attacker would, so the
// checks behind the checksum get tested too.
std::string forge(const std::string& from, const std::string& to) {
    std::string content = savegame::serialise(sampleSave());
    content = content.substr(0, content.rfind("checksum="));
    const std::size_t at = content.find(from);
    CHECK(at != std::string::npos);
    content.replace(at, from.size(), to);
    std::uint64_t hash = 14695981039346656037ULL;
    for (char c : content) hash = (hash ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
    std::string hex;
    for (; hash != 0; hash >>= 4) hex.insert(hex.begin(), "0123456789abcdef"[hash & 15]);
    return content + "checksum=" + hex + "\n";
}

void testSaveFiles() {
    const SavedMatch original = sampleSave();
    const std::string content = savegame::serialise(original);
    SavedMatch loaded;
    std::string error;
    CHECK(savegame::parse(content, loaded, error));
    CHECK(loaded.nameX == "Wei Chyeh" && loaded.score.xWins == 2 && loaded.assisted);
    CHECK(snapshot(*loaded.state) == snapshot(*original.state));
    CHECK(loaded.state->hash() == original.state->hash());  // Includes mark ages.
    CHECK(loaded.state->undo());

    std::string edited = content;
    edited.replace(edited.find("scoreX=2"), 8, "scoreX=9");
    CHECK(!savegame::parse(edited, loaded, error));

    CHECK(savegame::parse(forge("scoreX=2", "scoreX=3"), loaded, error));  // forge() works.
    const char* const attacks[][2] = {
        {"moves=00;01;", "moves=00;00;"}, {"moves=00;", "moves=99;"},
        {"moves=00;", "moves=0;"},        {"size=3", "size=99"},
        {"size=3", "size=-3"},            {"win=3", "win=0"},
        {"size=3", "size=99999999999"},   {"variant=Infinity", "variant=Chess"},
        {"Wei Chyeh", "\033[2JWei"},      {"Wei Chyeh", "a,b"},
        {"kindX=human", "kindX=root"},    {"scoreX=2", "scoreX=abc"},
        {"assisted=1", "assisted=7"},     {"draws=0", "size=3"},
        {"TICTACTOE-SAVE 1", "TICTACTOE-SAVE 2"}};
    for (const auto& attack : attacks) {
        CHECK(!savegame::parse(forge(attack[0], attack[1]), loaded, error));
    }
    CHECK(!savegame::parse("", loaded, error));

    // Cheap fuzzing with a repaired checksum. Whatever the parser decides, it
    // must not crash or throw, and it must never accept a finished game.
    std::mt19937 random(11);
    const std::string body = content.substr(0, content.rfind("checksum="));
    for (int round = 0; round < 5000; ++round) {
        const std::size_t at = random() % body.size();
        std::string broken = body;
        for (int i = 0; i < 3; ++i) {
            broken[(at + random() % 8) % body.size()] = static_cast<char>(random() % 256);
        }
        std::uint64_t hash = 14695981039346656037ULL;
        for (char c : broken) hash = (hash ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
        std::string hex;
        for (; hash != 0; hash >>= 4) hex.insert(hex.begin(), "0123456789abcdef"[hash & 15]);
        if (savegame::parse(broken + "checksum=" + hex, loaded, error)) {
            CHECK(!loaded.state->isOver());
        }
    }

    const std::string path = "test_save.tmp.txt";
    CHECK(savegame::save(path, original));
    CHECK(savegame::save(path, original));  // Replacing an existing file works.
    CHECK(savegame::load(path, loaded, error));
    CHECK(text::writeFileAtomically(path, std::string(9000, 'x')));
    CHECK(!savegame::load(path, loaded, error));  // Over the size limit.
    std::remove(path.c_str());
}

void testLeaderboard() {
    PlayerRecord record;
    CHECK(Leaderboard::parseLine("Darren 0 1 0", record) && record.losses == 1);
    CHECK(Leaderboard::parseLine("Wei Chyeh,4,2,1", record) && record.name == "Wei Chyeh");
    CHECK(Leaderboard::parseLine("Wei Chyeh 4 2 1\r", record) && record.wins == 4);
    for (const char* bad : {"", "Darren", "Darren 1 2", "Darren,1,x,3", "Darren,-1,0,0",
                            "Darren,1,2,99999999999", "\033[31mEvil,1,2,3", ",1,2,3"}) {
        CHECK(!Leaderboard::parseLine(bad, record));
    }
    const std::string path = "test_board.tmp.txt";
    CHECK(text::writeFileAtomically(path, "Darren 0 1 0\nrubbish\nWeiC 1 0 0"));
    Leaderboard board(path);
    board.load();
    CHECK(board.skippedLines() == 1 && board.ranking().size() == 2);
    CHECK(board.ranking().front().name == "WeiC");
    CHECK(board.record("Darren", Result::Win) && board.record("Darren", Result::Win));
    Leaderboard again(path);
    again.load();
    CHECK(again.ranking().front().name == "Darren" && again.ranking().front().wins == 2);
    std::remove(path.c_str());
}

void testInput() {
    Action action(Action::Type::Help);
    CHECK(ConsoleUI::parseAction("2 3", 3, action) && action.move == Move(1, 2));
    CHECK(ConsoleUI::parseAction(" 2,3 ", 3, action) && action.move == Move(1, 2));
    CHECK(ConsoleUI::parseAction("UNDO", 3, action) && action.type == Action::Type::Undo);
    for (const char* bad : {"", "2", "0 1", "4 1", "1 2 3", "a b", "-1 2", "99999999999 1", ","}) {
        CHECK(!ConsoleUI::parseAction(bad, 3, action));
    }
    CHECK(text::nameProblem("Ravi a/l Kumar").empty());
    for (const char* bad : {"", " ", "...", "AI", "Bob\n", "Bob,1", "\xC3\xA9",
                            "abcdefghijklmnopqrstuvwxyz"}) {
        CHECK(!text::nameProblem(bad).empty());
    }
}
}  // namespace

int main() {
    const struct {
        const char* name;
        void (*run)();
    } tests[] = {{"Line detection on every board size", testLineDetection},
                 {"Classic, Misere and Infinity rules", testVariants},
                 {"Ultimate rules", testUltimateRules},
                 {"Undo and redo", testUndoRedo},
                 {"Hard AI is perfect on 3x3", testHardIsPerfect},
                 {"Search results and pruning", testSearchFindings},
                 {"Medium AI wins, blocks and avoids losing", testMedium},
                 {"Save file validation", testSaveFiles},
                 {"Leaderboard parsing", testLeaderboard},
                 {"Keyboard input parsing", testInput}};
    for (const auto& test : tests) {
        std::cout << test.name << std::endl;
        test.run();
    }
    std::cout << "\n" << checks - failures << " of " << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
