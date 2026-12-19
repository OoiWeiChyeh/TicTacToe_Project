#include "AIPlayer.h"

#include <chrono>

#include "ConsoleUI.h"

AIPlayer::AIPlayer(Difficulty difficulty, std::uint32_t seed)
    : Player("AI (" + difficultyName(difficulty) + ")"), difficulty_(difficulty), random_(seed) {
    if (difficulty == Difficulty::Hard) search_.reset(new Search(seed));
}

std::uint32_t AIPlayer::freshSeed() {
    // std::random_device can return the same sequence on every run with older
    // MinGW builds, so the clock is mixed in. Fine for a game, not for a key.
    std::random_device device;
    const std::uint64_t ticks = static_cast<std::uint64_t>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    return static_cast<std::uint32_t>(device() ^ ticks ^ (ticks >> 32));
}

std::string AIPlayer::kindOf(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy: return "ai-easy";
        case Difficulty::Medium: return "ai-medium";
        case Difficulty::Hard: break;
    }
    return "ai-hard";
}

Action AIPlayer::nextAction(const GameState& state, ConsoleUI& ui) {
    ui.message(name() + " is thinking...");
    const Move move = chooseMove(state);
    if (lastSearch_.milliseconds < 400) ui.pause(400);
    return Action(move);
}

Move AIPlayer::chooseMove(const GameState& state) {
    if (difficulty_ == Difficulty::Easy) return chooseRandom(state.legalMoves());
    if (difficulty_ == Difficulty::Medium) return chooseMedium(state);
    SearchLimits limits;
    limits.timeMs = HARD_TIME_MS;
    lastSearch_ = search_->findBestMove(state, limits);
    return lastSearch_.move;
}

Move AIPlayer::chooseRandom(const std::vector<Move>& moves) {
    std::uniform_int_distribution<std::size_t> pick(0, moves.size() - 1);
    return moves[pick(random_)];
}

// Win now if possible, otherwise never leave the opponent a winning reply,
// otherwise random. Looking at the reply covers blocking, and unlike a plain
// "find two in a row" scan it also behaves in Misere, Infinity and Ultimate.
Move AIPlayer::chooseMedium(const GameState& state) {
    const Outcome win = winFor(state.toMove());
    const Outcome loss = winFor(opponentOf(state.toMove()));
    const std::vector<Move> moves = state.legalMoves();
    std::unique_ptr<GameState> work = state.clone();

    std::vector<Move> safe;
    std::vector<Move> notLosing;
    int bestValue = 0;
    for (const Move& move : moves) {
        work->apply(move);
        const Outcome result = work->outcome();
        bool replyWins = false;
        for (const Move& reply : work->legalMoves()) {
            work->apply(reply);
            replyWins = work->outcome() == loss;
            work->revert();
            if (replyWins) break;
        }
        work->revert();

        if (result == win) return move;
        if (result == loss) continue;
        notLosing.push_back(move);
        if (replyWins) continue;

        const int value = state.tacticalValue(move);
        if (value > bestValue) {
            bestValue = value;
            safe.clear();
        }
        if (value == bestValue) safe.push_back(move);
    }
    if (!safe.empty()) return chooseRandom(safe);
    return chooseRandom(notLosing.empty() ? moves : notLosing);
}
