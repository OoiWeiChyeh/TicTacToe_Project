# Tic-Tac-Toe in C++

A console Tic-Tac-Toe game with a minimax AI, boards from 3x3 up to 9x9, and four rule sets. It started as a fixed 3x3 game in a single class. Version 2.0 is a rewrite that splits the rules, the AI, the storage and the screen into separate classes, so each part can be tested without the others.

```
      1   2   3
    ╔═══╤═══╤═══╗
  1 ║[X]│[X]│[X]║
    ╟───┼───┼───╢
  2 ║   │ O │   ║
    ╟───┼───┼───╢
  3 ║   │   │ O ║
    ╚═══╧═══╧═══╝
```

## Features

**AI**
- Easy plays random legal moves.
- Medium takes a win, blocks a loss, and otherwise plays randomly.
- Hard uses minimax with alpha-beta pruning, iterative deepening and a transposition table, with about two seconds per move.
- After each Hard move the game shows how many positions were searched, and whether the result is exact or an estimate.

**Game modes**
- Classic: K in a row wins, on any board from 3x3 to 9x9.
- Misere: whoever completes the line loses.
- Infinity: only your newest K marks stay on the board. The one about to vanish is shown in lower case.
- Ultimate: nine small boards inside one big board. The cell you choose decides where your opponent plays next.
- Player vs player, player vs AI, or AI vs AI.

**Playing**
- Undo, redo, hints, and a replay at the end of each game.
- Three save slots, plus a leaderboard ranked by wins.
- Colour and box-drawing characters, with `--ascii` and `--no-color` for terminals that cannot show them.

Hints, and undo against the AI, make a game unranked. Beating Hard with its own advice should not really count.

## Build and run

You need a C++11 compiler and nothing else.

| Tool | Command |
| --- | --- |
| Linux or macOS | `make`, then `./build/tictactoe` |
| Windows with MinGW | `mingw32-make`, then `build\tictactoe.exe` |
| Dev-C++ 5.11 | Open `TicTacToe_Project.dev` and press F11 |
| Directly with g++ | `g++ -std=c++11 -O2 src/*.cpp -o tictactoe` |

Run the tests with `make test` (or `mingw32-make test`). To see the pruning comparison, start the game with `--benchmark`.

The current C++ standard is C++23 (ISO/IEC, 2024). I stayed with C++11 because Dev-C++ 5.11 ships GCC 4.9.2, and the project should still open in the IDE it was made in.

## Controls

| Type | What happens |
| --- | --- |
| `2 3` or `2,3` | Play row 2, column 3 |
| `undo`, `u` | Step back. Against the AI this is one full turn |
| `redo`, `r` | Step forward again |
| `hint`, `h` | Ask the Hard AI for a move |
| `save`, `s` | Save to slot 1, 2 or 3 |
| `help`, `?` | List the commands |
| `quit`, `q` | Back to the menu |

## How the code is organised

| File in `src/` | Job |
| --- | --- |
| `Board` | The NxN grid and the K in a row check |
| `GameState` | Base class: turns, result, undo and redo stacks |
| `LineGame` | Classic, Misere and Infinity rules |
| `UltimateGame` | Ultimate rules, built from ten `Board` objects |
| `Search` | Minimax, pruning and the transposition table |
| `Player`, `AIPlayer` | Human and computer players behind one interface |
| `SaveGame`, `Leaderboard`, `TextUtil` | Files, parsing and validation |
| `ConsoleUI` | All drawing and keyboard input |
| `GameEngine` | Menus and the turn loop |

`Search` only knows about `GameState`, so one AI plays all four modes.

One choice may look odd. Infinity is a first in, first out rule, which suggests `std::queue`. Undo, however, has to put the oldest mark back at the front, and a queue cannot do that, so the code uses `std::deque`.

## Is the AI really unbeatable?

On a 3x3 board, yes, for Classic and Misere. The tests visit all 4,520 reachable positions where a move is still possible, and check each Hard move against a second, much simpler solver. Hard never gives away a draw or a win.

Published work tends to rely on sample games instead. Pradana and Litanianda (2024, p. 5662) report 9 wins and 11 draws over 20 games. That fits perfect play, but 20 games cannot prove it, and 3x3 is small enough to check completely. I would also question the claim by Putri et al. (2024, p. 305) that their AI learns human patterns. Plain minimax has no memory of past opponents. It searches, and that is all.

Elsewhere the word needs more care. The search shows that some setups are forced wins for whoever moves first:

| Setup | Result with perfect play |
| --- | --- |
| Classic 3x3, 3 in a row | Draw |
| Misere 3x3, 3 in a row | Draw |
| Classic 4x4, 4 in a row | Draw |
| Classic 4x4, 3 in a row | First player wins by move 5 |
| Classic 5x5, 3 in a row | First player wins by move 5 |
| Infinity 3x3, 3 in a row | First player wins by move 13 |

If you move first in one of the last three and play perfectly, no AI can stop you. On larger boards and in Ultimate, Hard runs out of time before the end of the game and falls back on an estimate, so it is strong but not proven. From 6x6 up (except Misere) it also only considers cells within two steps of an existing mark.

### What pruning saves

Solving an empty 3x3 board on my machine:

| Method | Positions visited | Share | Time |
| --- | ---: | ---: | ---: |
| Plain minimax | 549,945 | 100% | 100.6 ms |
| Alpha-beta | 12,931 | 2.4% | 2.5 ms |
| Alpha-beta and table | 3,242 | 0.6% | 0.8 ms |

All three agree on the result, a draw. Putri et al. (2024, p. 305) similarly found that pruning made decisions more efficient without hurting the quality of play.

### Hard against Medium

Here Hard had only 0.2 seconds per move, and the players took turns to start.

| Setup | Games | Hard won | Drawn | Hard lost |
| --- | ---: | ---: | ---: | ---: |
| Classic 3x3, 3 in a row | 100 | 35 | 65 | 0 |
| Classic 4x4, 4 in a row | 20 | 1 | 19 | 0 |
| Classic 5x5, 4 in a row | 20 | 20 | 0 | 0 |
| Infinity 3x3 | 20 | 20 | 0 | 0 |
| Ultimate | 20 | 20 | 0 | 0 |

Except for 3x3, these are small samples against a fairly weak opponent. They suggest the AI is sound, but they do not prove it.

## Security notes

A local game has a small attack surface. Even so, it reads files that anyone can edit, so it treats them as untrusted.

- **Input validation.** Version 1 crashed at startup on the `leaderboard.txt` in this very repository, because the file used spaces, the code expected commas, and `stoi` threw an exception nobody caught. Both formats now load, and damaged lines are skipped. Improper input validation ranked 12th in the 2024 CWE Top 25 (MITRE, 2024).
- **Path traversal.** Ranked 5th in the same list (MITRE, 2024). Save files use numbered slots, so typed text never becomes part of a file path.
- **Data integrity.** OWASP (2025) lists failing to verify the integrity of data as a top ten risk. A save file stores the list of moves, not the board, and loading replays each move through the real rules. An impossible position is therefore rejected, even if the checksum is correct.
- **Terminal escape codes.** Names come from an allowlist of characters, so an edited file cannot send control codes to the terminal.
- **Memory safety.** CISA et al. (2023) urge software makers to plan a move to memory safe languages, and C++ is not one. This project uses standard containers, checked board access and no manual `delete`, which lowers the risk without removing it.
- **No shell calls.** Version 1 ran `system("cls")` to clear the screen. Version 2 uses terminal sequences, which Windows supports once the program turns them on (Microsoft, 2026).

The checksum in a save file is not a security control. It catches accidents, but anyone can work out a new one. Signing the file would not help much either, because the key would have to ship inside the program. The leaderboard is plain text and can be edited by hand.

## Testing

`make test` runs 75,613 checks in about four seconds. They cover every possible line on every board size, undo and redo over 200 random games, the full 3x3 proof, 15 forged save files, and 5,000 randomly damaged ones. A GitHub Actions workflow is set to run the same tests on Linux, then repeat them with address and undefined behaviour sanitizers.

## Known limits

- Names accept English letters only, which leaves out many real names. Proper Unicode support would need more work.
- A save slot is cleared when its game ends, so one win cannot be counted twice. Copying the file first gets around that.
- The Ultimate AI depends on a hand-written scoring function. Combining minimax with Monte Carlo tree search, as Vieira, Tavares and Ribas (2023) do for general game playing, could be a good next step.

## References

CISA et al. (2023) *The case for memory safe roadmaps: why both C-suite executives and technical experts need to take memory safe coding seriously*. Available at: https://www.cisa.gov/resources-tools/resources/case-memory-safe-roadmaps (Accessed: 19 December 2026).

ISO/IEC (2024) *ISO/IEC 14882:2024 Programming languages: C++*. 7th edn. Geneva: International Organization for Standardization. Available at: https://www.iso.org/standard/83626.html (Accessed: 19 December 2026).

Microsoft (2026) *Console virtual terminal sequences*. Available at: https://learn.microsoft.com/en-us/windows/console/console-virtual-terminal-sequences (Accessed: 19 December 2026).

MITRE (2024) *2024 CWE top 25 most dangerous software weaknesses*. Available at: https://cwe.mitre.org/top25/archive/2024/2024_top25_list.html (Accessed: 19 December 2026).

OWASP (2025) *A08:2025 Software or data integrity failures*. Available at: https://owasp.org/Top10/2025/A08_2025-Software_or_Data_Integrity_Failures/ (Accessed: 19 December 2026).

Pradana, Y.F. and Litanianda, Y. (2024) 'Penerapan algoritma minimax dengan alpha-beta pruning pada permainan tic-tac-toe menggunakan framework Flutter', *JATI (Jurnal Mahasiswa Teknik Informatika)*, 8(4), pp. 5662-5668. Available at: https://ejournal.itn.ac.id/index.php/jati/article/download/10006/5760/ (Accessed: 19 December 2026).

Putri, N.R., Fitriani, N., Pranatawijaya, V.H. and Priskila, R. (2024) 'Kecerdasan buatan dalam permainan tic-tac-toe melalui algoritma minimax dengan optimasi alpha-beta pruning', *Jurnal Minfo Polgan*, 13(1), pp. 305-315. Available at: https://doi.org/10.33395/jmp.v13i1.13594 (Accessed: 19 December 2026).

Vieira, M.A.A.A., Tavares, A.R. and Ribas, R.P. (2023) 'Hybrid minimax-MCTS and difficulty adjustment for general game playing', *arXiv* [Preprint]. Available at: https://doi.org/10.48550/arXiv.2310.16581 (Accessed: 19 December 2026).

### Citing this project

In the text: (Ooi, 2026)

Ooi, W.C. (2026) *TicTacToe_Project* (Version 2.0) [Computer program]. Available at: https://github.com/OoiWeiChyeh/TicTacToe_Project (Accessed: 19 December 2026).

## Author

Ooi Wei Chyeh (Wayden). First version 15 September 2024, version 2.0 December 2026.
