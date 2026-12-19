#include "Search.h"

#include <algorithm>
#include <cstdlib>

namespace {
const std::size_t TABLE_SIZE = std::size_t(1) << 19;  // Must be a power of two.
const int MAX_PLY = 1000;
const int INFINITE_SCORE = Search::WIN_SCORE + 1;

// Win scores encode the distance from the root. The table needs the distance
// from the stored position instead, or the same entry would be wrong elsewhere.
int toTable(int score, int ply) {
    if (!Search::isDecisive(score)) return score;
    return score > 0 ? score + ply : score - ply;
}

int fromTable(int score, int ply) {
    if (!Search::isDecisive(score)) return score;
    return score > 0 ? score - ply : score + ply;
}
}  // namespace

Search::Search(std::uint32_t seed) : table_(TABLE_SIZE), random_(seed), aborted_(false) {}

bool Search::isDecisive(int score) {
    return std::abs(score) > WIN_SCORE - MAX_PLY;
}

bool Search::outOfTime() {
    // Reading the clock at every node would cost more than it is worth.
    if (!aborted_ && limits_.timeMs > 0 && (stats_.nodes & 255) == 0) {
        aborted_ = std::chrono::steady_clock::now() >= deadline_;
    }
    return aborted_;
}

void Search::orderMoves(std::vector<Move>& moves, const Move& first, int gridSize) {
    // Good moves first means more cutoffs. Central cells touch more lines.
    std::stable_sort(moves.begin(), moves.end(), [&](const Move& a, const Move& b) {
        if (a == first || b == first) return a == first && b != first;
        const int middle = gridSize - 1;
        const int distanceA = std::abs(2 * a.row - middle) + std::abs(2 * a.col - middle);
        const int distanceB = std::abs(2 * b.row - middle) + std::abs(2 * b.col - middle);
        return distanceA < distanceB;
    });
}

int Search::negamax(GameState& state, int depth, int ply, int alpha, int beta) {
    ++stats_.nodes;
    if (outOfTime()) return 0;

    if (state.isOver()) {
        if (state.outcome() == Outcome::Draw) return 0;
        const bool won = state.outcome() == winFor(state.toMove());
        // Subtracting ply makes the AI win quickly and lose slowly.
        return won ? WIN_SCORE - ply : ply - WIN_SCORE;
    }
    if (depth == 0) {
        return state.toMove() == PLAYER_X ? state.evaluate() : -state.evaluate();
    }

    const int originalAlpha = alpha;
    const std::uint64_t key = limits_.useTable ? state.hash() : 0;
    Entry* entry = limits_.useTable ? &table_[key & (TABLE_SIZE - 1)] : nullptr;
    Move tableMove;
    if (entry && entry->bound != Bound::None && entry->key == key) {
        tableMove = Move(entry->row, entry->col);
        if (entry->depth >= depth) {
            const int score = fromTable(entry->score, ply);
            if (entry->bound == Bound::Exact ||
                (entry->bound == Bound::Lower && score >= beta) ||
                (entry->bound == Bound::Upper && score <= alpha)) {
                ++stats_.tableHits;
                return score;
            }
        }
    }

    std::vector<Move> moves = state.searchMoves();
    orderMoves(moves, tableMove, state.gridSize());

    int best = -INFINITE_SCORE;
    Move bestMove;
    for (const Move& move : moves) {
        state.apply(move);
        const int score = limits_.alphaBeta
                              ? -negamax(state, depth - 1, ply + 1, -beta, -alpha)
                              : -negamax(state, depth - 1, ply + 1, -INFINITE_SCORE, INFINITE_SCORE);
        state.revert();
        if (aborted_) return 0;

        if (score > best) {
            best = score;
            bestMove = move;
        }
        alpha = std::max(alpha, best);
        if (limits_.alphaBeta && alpha >= beta) {
            ++stats_.cutoffs;
            break;  // The opponent already has something better elsewhere.
        }
    }

    if (entry) {
        entry->key = key;
        entry->score = toTable(best, ply);
        entry->row = static_cast<std::int8_t>(bestMove.row);
        entry->col = static_cast<std::int8_t>(bestMove.col);
        entry->depth = static_cast<std::int8_t>(depth);
        entry->bound = best <= originalAlpha ? Bound::Upper
                       : best >= beta        ? Bound::Lower
                                             : Bound::Exact;
    }
    return best;
}

SearchResult Search::findBestMove(const GameState& state, const SearchLimits& limits) {
    limits_ = limits;
    stats_ = SearchResult();
    aborted_ = false;
    const auto start = std::chrono::steady_clock::now();
    deadline_ = start + std::chrono::milliseconds(limits.timeMs);

    // Entries from another rule set would be nonsense on this one.
    const GameConfig& config = state.config();
    if (config.variant != tableConfig_.variant || config.size != tableConfig_.size ||
        config.winLength != tableConfig_.winLength) {
        std::fill(table_.begin(), table_.end(), Entry());
        tableConfig_ = config;
    }

    std::unique_ptr<GameState> work = state.clone();
    std::vector<Move> moves = work->searchMoves();
    if (moves.empty()) return stats_;

    // Shuffling first means equally good moves do not always come out the same.
    std::shuffle(moves.begin(), moves.end(), random_);
    orderMoves(moves, Move(), work->gridSize());
    stats_.move = moves.front();

    const int deepest = std::min(limits.maxDepth, work->maxPliesLeft());
    for (int depth = limits.iterative ? 1 : deepest; depth <= deepest; ++depth) {
        int alpha = -INFINITE_SCORE;
        Move best;
        for (const Move& move : moves) {
            work->apply(move);
            const int score = -negamax(*work, depth - 1, 1, -INFINITE_SCORE,
                                       limits.alphaBeta ? -alpha : INFINITE_SCORE);
            work->revert();
            if (aborted_) break;
            if (score > alpha) {
                alpha = score;
                best = move;
            }
        }
        if (aborted_) break;  // Half an iteration is not worth trusting.

        stats_.move = best;
        stats_.score = alpha;
        stats_.depth = depth;
        const bool proven = isDecisive(alpha) && WIN_SCORE - std::abs(alpha) <= depth;
        stats_.solved = state.searchIsExhaustive() && (proven || depth == work->maxPliesLeft());
        if (proven) break;
        std::stable_partition(moves.begin(), moves.end(),
                              [&](const Move& m) { return m == best; });
    }

    stats_.milliseconds = std::chrono::duration<double, std::milli>(
                              std::chrono::steady_clock::now() - start).count();
    return stats_;
}
