#include "GameEngine.h"

#include <cstdio>
#include <iomanip>
#include <sstream>

#include "AIPlayer.h"

GameEngine::GameEngine(ConsoleUI& ui, const std::string& leaderboardPath)
    : ui_(ui), leaderboard_(leaderboardPath) {
    leaderboard_.load();
}

void GameEngine::run() {
    while (true) {
        ui_.clear();
        ui_.title("TIC-TAC-TOE");
        ui_.message("  1. Player vs Player\n"
                    "  2. Player vs AI\n"
                    "  3. AI vs AI (watch)\n"
                    "  4. Load a saved game\n"
                    "  5. Leaderboard\n"
                    "  6. AI search benchmark\n"
                    "  7. How to play\n"
                    "  8. Exit");
        switch (ui_.askNumber("Choose", 1, 8, 2)) {
            case 1: startNewMatch(Mode::HumanVsHuman); break;
            case 2: startNewMatch(Mode::HumanVsAI); break;
            case 3: startNewMatch(Mode::AIVsAI); break;
            case 4: loadMatch(); break;
            case 5: showLeaderboard(); break;
            case 6:
                ui_.clear();
                runBenchmark();
                ui_.waitForEnter();
                break;
            case 7: showHelp(); break;
            default: ui_.message("Thanks for playing!"); return;
        }
    }
}

GameConfig GameEngine::askConfig() const {
    ui_.message("\n  1. Classic   K in a row wins\n"
                "  2. Misere    K in a row loses\n"
                "  3. Infinity  only your newest K marks stay on the board\n"
                "  4. Ultimate  nine boards inside one big board");
    GameConfig config;
    switch (ui_.askNumber("Variant", 1, 4, 1)) {
        case 2: config.variant = Variant::Misere; break;
        case 3: config.variant = Variant::Infinity; break;
        case 4: config.variant = Variant::Ultimate; return config;
        default: break;
    }
    config.size = ui_.askNumber("Board size N, for an NxN board", MIN_BOARD_SIZE, MAX_BOARD_SIZE, 3);
    if (config.size > 3) {
        // Three in a row is a quick forced win for X on bigger boards, so the
        // suggested default is longer.
        const int suggested = config.size <= 5 ? 4 : 5;
        config.winLength = ui_.askNumber("How many in a row", 3, config.size, suggested);
    }
    return config;
}

std::unique_ptr<Player> GameEngine::askAI(const std::string& prompt) const {
    const int level = ui_.askNumber(prompt + " 1 Easy, 2 Medium, 3 Hard", 1, 3, 3);
    const Difficulty difficulty = level == 1   ? Difficulty::Easy
                                  : level == 2 ? Difficulty::Medium
                                               : Difficulty::Hard;
    return std::unique_ptr<Player>(new AIPlayer(difficulty, AIPlayer::freshSeed()));
}

void GameEngine::startNewMatch(Mode mode) {
    Match match;
    const GameConfig config = askConfig();
    if (mode == Mode::AIVsAI) {
        match.playerX = askAI("AI for X:");
        match.playerO = askAI("AI for O:");
    } else if (mode == Mode::HumanVsAI) {
        lastNameX_ = ui_.askName("Your name", lastNameX_, "");
        std::unique_ptr<Player> human(new HumanPlayer(lastNameX_));
        std::unique_ptr<Player> ai = askAI("Difficulty:");
        const bool humanFirst = ui_.askNumber("Who goes first? 1 You, 2 AI", 1, 2, 1) == 1;
        match.playerX = std::move(humanFirst ? human : ai);
        match.playerO = std::move(humanFirst ? ai : human);
    } else {
        lastNameX_ = ui_.askName("Player X name", lastNameX_, "");
        if (lastNameO_ == lastNameX_) lastNameO_.clear();
        lastNameO_ = ui_.askName("Player O name", lastNameO_, lastNameX_);
        match.playerX.reset(new HumanPlayer(lastNameX_));
        match.playerO.reset(new HumanPlayer(lastNameO_));
    }
    match.state = GameState::create(config);
    playMatch(match);
}

void GameEngine::playMatch(Match& match) {
    while (playOneGame(match)) {
        finishGame(match);
        if (ui_.askYesNo("Watch a replay?", false)) replay(*match.state);
        if (!ui_.askYesNo("Play again with the same settings?", true)) return;
        match.state = GameState::create(match.state->config());
        match.assisted = false;
    }
}

void GameEngine::drawScreen(const Match& match, const std::string& note, const Move& hint) const {
    ui_.clear();
    ui_.title(describe(match.state->config()));
    std::ostringstream line;
    line << match.playerX->name() << " (X) " << match.score.xWins << "  |  " << match.playerO->name()
         << " (O) " << match.score.oWins << "  |  Draws " << match.score.draws;
    ui_.message(line.str());
    ui_.renderBoard(*match.state, hint);
    if (!note.empty()) ui_.message(note);
}

bool GameEngine::playOneGame(Match& match) {
    std::string note;
    Move hint;
    while (!match.state->isOver()) {
        drawScreen(match, note, hint);
        note.clear();
        hint = Move();

        Player& player = match.current();
        const Action action = player.nextAction(*match.state, ui_);
        switch (action.type) {
            case Action::Type::Move: {
                match.state->play(action.move);
                std::ostringstream text;
                text << player.name() << " played " << action.move.row + 1 << " "
                     << action.move.col + 1 << ".";
                const AIPlayer* ai = dynamic_cast<const AIPlayer*>(&player);
                if (ai && ai->lastSearch().nodes > 0) {
                    const SearchResult& search = ai->lastSearch();
                    text << " Searched " << search.nodes << " positions, " << search.depth
                         << " moves deep, in " << static_cast<int>(search.milliseconds) << " ms"
                         << (search.solved ? " (exact)." : " (estimate).");
                }
                note = text.str();
                break;
            }
            case Action::Type::Undo: note = undoTurn(match); break;
            case Action::Type::Redo: note = redoTurn(match); break;
            case Action::Type::Hint: {
                ui_.message("Working out a hint...");
                AIPlayer adviser(Difficulty::Hard, AIPlayer::freshSeed());
                hint = adviser.chooseMove(*match.state);
                match.assisted = true;
                note = "Hint: try " + std::to_string(hint.row + 1) + " " +
                       std::to_string(hint.col + 1) + ", marked with ?. This game is now unranked.";
                break;
            }
            case Action::Type::Save: note = saveMatch(match); break;
            case Action::Type::Help:
                showCommands();
                ui_.waitForEnter();
                break;
            case Action::Type::Quit:
                if (ui_.askYesNo("Leave this game? Unsaved progress is lost.", false)) return false;
                break;
        }
    }
    return true;
}

// Against the AI, undo goes back to the human's previous turn. Undoing only the
// AI's reply would be pointless, as it would simply move again.
std::string GameEngine::undoTurn(Match& match) const {
    GameState& state = *match.state;
    const int steps = match.hasAI() ? 2 : 1;
    if (state.pliesPlayed() < steps) return "Nothing to undo.";
    for (int i = 0; i < steps; ++i) state.undo();
    if (!match.hasAI()) return "Move undone.";
    match.assisted = true;
    return "Turn undone. This game is now unranked.";
}

std::string GameEngine::redoTurn(Match& match) const {
    GameState& state = *match.state;
    if (!state.redo()) return "Nothing to redo.";
    if (match.hasAI()) state.redo();
    return "Move restored.";
}

std::string GameEngine::saveMatch(Match& match) const {
    const int slot = ui_.askNumber("Save to which slot", 1, savegame::SLOT_COUNT, 1);
    const std::string path = savegame::slotPath(slot);
    SavedMatch existing;
    std::string error;
    if (savegame::load(path, existing, error) &&
        !ui_.askYesNo("Slot " + std::to_string(slot) + " is in use. Replace it?", false)) {
        return "Save cancelled.";
    }
    SavedMatch saved;
    saved.config = match.state->config();
    saved.kindX = match.playerX->kind();
    saved.kindO = match.playerO->kind();
    saved.nameX = match.playerX->name();
    saved.nameO = match.playerO->name();
    saved.score = match.score;
    saved.assisted = match.assisted;
    saved.state = match.state->clone();
    if (!savegame::save(path, saved)) return "Could not write " + path + ".";
    match.slots.insert(slot);
    return "Saved to " + path + ". The slot is cleared once this game is finished.";
}

void GameEngine::finishGame(Match& match) {
    const Outcome outcome = match.state->outcome();
    std::string note = "It is a draw.";
    if (outcome == Outcome::Draw) {
        ++match.score.draws;
    } else {
        const bool xWon = outcome == Outcome::XWins;
        ++(xWon ? match.score.xWins : match.score.oWins);
        note = (xWon ? match.playerX : match.playerO)->name() + " wins!";
    }
    drawScreen(match, note);

    // Otherwise the same save could be reloaded to count one win many times.
    for (int slot : match.slots) std::remove(savegame::slotPath(slot).c_str());
    match.slots.clear();

    if (!match.hasHuman()) return;
    if (match.assisted) {
        ui_.message("Unranked game, so the leaderboard is unchanged.");
        return;
    }
    const struct {
        const Player* player;
        Outcome win;
    } seats[] = {{match.playerX.get(), Outcome::XWins}, {match.playerO.get(), Outcome::OWins}};
    bool saved = true;
    for (const auto& seat : seats) {
        if (!seat.player->isHuman()) continue;
        const Result result = outcome == Outcome::Draw ? Result::Draw
                              : outcome == seat.win    ? Result::Win
                                                       : Result::Loss;
        saved = leaderboard_.record(seat.player->name(), result) && saved;
    }
    if (!saved) ui_.message("Warning: the leaderboard file could not be written.");
}

void GameEngine::replay(const GameState& finished) const {
    const std::vector<Move> moves = finished.moveList();
    std::unique_ptr<GameState> state = GameState::create(finished.config());
    for (std::size_t i = 0; i < moves.size(); ++i) {
        state->play(moves[i]);
        ui_.clear();
        ui_.title("Replay: move " + std::to_string(i + 1) + " of " + std::to_string(moves.size()));
        ui_.renderBoard(*state);
        ui_.pause(700);
    }
}

void GameEngine::loadMatch() {
    ui_.clear();
    ui_.title("LOAD GAME");
    for (int slot = 1; slot <= savegame::SLOT_COUNT; ++slot) {
        SavedMatch saved;
        std::string error;
        std::string line = "  " + std::to_string(slot) + ". ";
        if (savegame::load(savegame::slotPath(slot), saved, error)) {
            line += describe(saved.config) + ", " + std::to_string(saved.state->pliesPlayed()) +
                    " moves played";
        } else {
            line += "not available";
        }
        ui_.message(line);
    }
    const int slot = ui_.askNumber("Slot, or 0 to go back", 0, savegame::SLOT_COUNT, 0);
    if (slot == 0) return;

    SavedMatch saved;
    std::string error;
    if (!savegame::load(savegame::slotPath(slot), saved, error)) {
        ui_.message("Cannot load slot " + std::to_string(slot) + ": " + error + ".");
        ui_.waitForEnter();
        return;
    }
    Match match;
    match.playerX = Player::create(saved.kindX, saved.nameX);
    match.playerO = Player::create(saved.kindO, saved.nameO);
    match.score = saved.score;
    match.assisted = saved.assisted;
    match.slots.insert(slot);
    match.state = std::move(saved.state);
    playMatch(match);
}

void GameEngine::showLeaderboard() {
    ui_.clear();
    ui_.title("LEADERBOARD");
    const std::vector<PlayerRecord> rows = leaderboard_.ranking();
    if (rows.empty()) {
        ui_.message("No ranked games yet.");
    } else {
        std::ostringstream table;
        table << std::left << std::setw(4) << "#" << std::setw(21) << "Player" << std::right
              << std::setw(5) << "Won" << std::setw(6) << "Lost" << std::setw(7) << "Drawn"
              << std::setw(8) << "Rate" << "\n";
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const PlayerRecord& r = rows[i];
            table << std::left << std::setw(4) << i + 1 << std::setw(21) << r.name << std::right
                  << std::setw(5) << r.wins << std::setw(6) << r.losses << std::setw(7) << r.draws
                  << std::setw(7) << std::fixed << std::setprecision(1) << r.winRate() << "%\n";
        }
        ui_.message(table.str());
    }
    if (leaderboard_.skippedLines() > 0) {
        ui_.message(std::to_string(leaderboard_.skippedLines()) + " damaged line(s) were ignored.");
    }
    const std::string answer = ui_.askLine("Type reset to clear it, or press Enter to go back: ");
    if (answer == "reset" && ui_.askYesNo("Really delete every record?", false)) {
        ui_.message(leaderboard_.reset() ? "Leaderboard cleared." : "Could not write the file.");
        ui_.waitForEnter();
    }
}

void GameEngine::showCommands() const {
    ui_.message("\n  2 3       play row 2, column 3 (2,3 also works)\n"
                "  undo, u   step back (against the AI, one full turn)\n"
                "  redo, r   step forward again\n"
                "  hint, h   ask the Hard AI for a move\n"
                "  save, s   store the game in one of three slots\n"
                "  quit, q   return to the menu\n"
                "\n  A hint, or an undo against the AI, makes the game unranked.\n");
}

void GameEngine::showHelp() const {
    ui_.clear();
    ui_.title("HOW TO PLAY");
    ui_.message("X always moves first. The latest move is shown in (brackets).\n\n"
                "Classic   Get K marks in a row: across, down or diagonally.\n"
                "Misere    The same, except the player who makes the line loses.\n"
                "Infinity  You keep only K marks. Placing another removes your\n"
                "          oldest, which is shown in lower case beforehand. A game\n"
                "          that reaches 100 moves is a draw.\n"
                "Ultimate  Win three small boards in a row. The cell you pick sends\n"
                "          your opponent to the matching small board. If that board\n"
                "          is finished, they may play in any open one.\n\n"
                "During a game:");
    showCommands();
    ui_.waitForEnter();
}

void GameEngine::runBenchmark() const {
    ui_.title("SEARCH BENCHMARK");
    ui_.message("Empty 3x3 board, solved to the end each time.\n");
    const struct {
        const char* name;
        bool alphaBeta;
        bool table;
    } setups[] = {{"Plain minimax", false, false},
                  {"Alpha-beta", true, false},
                  {"Alpha-beta and table", true, true}};

    const std::unique_ptr<GameState> state = GameState::create(GameConfig());
    std::ostringstream table;
    table << std::left << std::setw(24) << "Method" << std::right << std::setw(10) << "Nodes"
          << std::setw(10) << "Share" << std::setw(10) << "ms" << "\n";
    double baseline = 0;
    for (const auto& setup : setups) {
        SearchLimits limits;
        limits.alphaBeta = setup.alphaBeta;
        limits.useTable = setup.table;
        limits.iterative = false;
        Search search(1);  // Fixed seed and an empty table, so runs are comparable.
        const SearchResult result = search.findBestMove(*state, limits);
        if (baseline == 0) baseline = static_cast<double>(result.nodes);
        table << std::left << std::setw(24) << setup.name << std::right << std::setw(10)
              << result.nodes << std::setw(9) << std::fixed << std::setprecision(1)
              << result.nodes * 100.0 / baseline << "%" << std::setw(10) << result.milliseconds << "\n";
    }
    ui_.message(table.str());
}
