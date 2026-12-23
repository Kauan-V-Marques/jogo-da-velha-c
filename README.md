# Tic-Tac-Toe in C

![Build](https://github.com/Kauan-V-Marques/jogo-da-velha-c/actions/workflows/build.yml/badge.svg)
![C](https://img.shields.io/badge/language-C99-A8B9CC?logo=c&logoColor=white)
![License: MIT](https://img.shields.io/badge/license-MIT-green)

Tic-tac-toe (*jogo da velha*) for the terminal, written in plain C99. It started as one of my first college projects (2023) to practice arrays, loops and conditionals, and grew into a small but complete program: an **unbeatable minimax opponent** (with a proof-by-exhaustion test), game modes, a scoreboard, save/replay of matches, a colored TUI, **libFuzzer** targets and CI with sanitizers, coverage and static analysis.

> The in-game prompts are in Portuguese (the original audience); code, tests and docs are in English.

## Features

- **Game modes**: two players on the same terminal (default), human vs computer, or computer vs computer as a demo
- **Computer opponent** with three levels:
  - `dificil` - negamax (minimax) with alpha-beta pruning; it never loses, prefers faster wins and breaks ties randomly so it is not predictable
  - `medio` - wins when it can, blocks your winning move, otherwise plays randomly
  - `facil` - random legal moves
- **Scoreboard** across "play again" rounds (wins, draws, matches and win streaks)
- **Save and replay**: `--salvar` writes the match to a small text file, `--replay` plays it back move by move; files are validated on load (no impossible matches)
- **Colored TUI**: colored symbols and the winning line highlighted; automatic only on a real terminal, respects [`NO_COLOR`](https://no-color.org), can be forced with `--cor` / `--sem-cor`
- **Reproducible matches**: `--semente N` seeds the computer's random choices
- Line-based input validation: non-numeric input, a missing number or extra tokens (`1 2 3`) are rejected without breaking the game
- Moves outside the board or on an occupied cell are refused with a message explaining why
- Detects wins on rows, columns and both diagonals, and draws after 9 moves (a win on the 9th move is still a win)
- End of input (Ctrl+D / EOF) exits cleanly, saving the moves played so far when `--salvar` is used

## Stack

| Area | Tooling |
| --- | --- |
| Language | C99, standard library only (plus `isatty` on POSIX for color detection) |
| Build | GNU Make, `-Wall -Wextra -Werror -pedantic -Wshadow -Wconversion` |
| Tests | Self-contained unit test runner (no framework) + Bash end-to-end matches |
| Fuzzing | libFuzzer targets (+ a plain driver that replays the corpus with any compiler) |
| Quality | AddressSanitizer + UBSan, gcov line coverage gate (90%), cppcheck |
| CI | GitHub Actions: gcc/clang matrix, sanitizers, 3-minute fuzzing, coverage + lint |

## Architecture

All game logic is pure (no I/O, no globals except a diagnostic counter), so it is unit tested directly; `main.c` only wires the terminal to the modules.

```mermaid
flowchart LR
    U[Player / stdin] -->|line of text| M[main.c<br/>game loop, modes]
    CLI[argv] --> O[opcoes.c<br/>CLI parser]
    O --> M
    M --> E[entrada.c<br/>input parsing]
    M --> T[tabuleiro.c<br/>board rules]
    M --> IA[ia.c<br/>minimax + alpha-beta]
    M --> P[placar.c<br/>scoreboard]
    M --> H[historico.c<br/>save / replay format]
    M --> TL[tela.c<br/>ANSI rendering]
    IA --> T
    H --> T
    H --> E
    F[fuzz/*.c<br/>libFuzzer] --> E
    F --> H
    F --> IA
```

### How the AI works

`ia.c` implements **negamax**, the symmetric form of minimax: the value of a position for the player to move is the maximum of the negated values of every reply. A win scores `10 - depth`, so the AI prefers the fastest win and the slowest loss. **Alpha-beta pruning** stops exploring a move as soon as it is proven worse than an option already found; from the empty board it visits about 34,000 positions instead of the 549,945 of plain minimax, a 16x reduction (the tests assert a budget of 100,000).

At the root every move gets an exact value, so `ia_jogadas_otimas()` returns *all* optimal moves and the AI picks one at random with a seeded xorshift generator.

The test `test_dificil_nunca_perde` is a **proof by exhaustion**: it walks the full game tree with the AI as player 1 and as player 2, trying every possible opponent reply and every move the AI considers optimal, and asserts zero losses:

```text
  AI as player 1: 10640 possible games, 7056 wins, 0 losses
  AI as player 2: 6112 possible games, 2528 wins, 0 losses
```

## How to build and play

```bash
make          # builds ./jogo_da_velha
make run      # builds and starts a two-player game
```

Type the row and column separated by a space, e.g. `1 2` marks row 1, column 2.

```bash
./jogo_da_velha --modo pvc                      # you (O) vs the unbeatable computer (X)
./jogo_da_velha --modo pvc --ia-comeca -n medio # computer opens, medium level
./jogo_da_velha --modo cvc --semente 42         # watch two computers play
./jogo_da_velha --salvar partida.txt            # save the last match
./jogo_da_velha --replay partida.txt            # replay it move by move
./jogo_da_velha --ajuda                         # all options
```

| Option | Meaning |
| --- | --- |
| `-m, --modo pvp\|pvc\|cvc` | two players (default), vs computer, computer vs computer |
| `-n, --nivel facil\|medio\|dificil` | computer strength (default `dificil`) |
| `--ia-comeca` | in `pvc`, the computer is player 1 and moves first |
| `--semente N` | seed for the computer's random choices (reproducible matches) |
| `-s, --salvar ARQUIVO` | save the moves of the last match |
| `-r, --replay ARQUIVO` | replay a saved match |
| `--cor` / `--sem-cor` | force colors on/off (default: auto, respects `NO_COLOR`) |

Options also accept the `--opcao=valor` form. Invalid options exit with code 2 and the usage text.

Without Make: `gcc -std=c99 -o jogo_da_velha src/*.c`. On Windows (MinGW) the output is `jogo_da_velha.exe` (colors are off unless `--cor` is given).

### Replay file format

```text
# jogo-da-velha replay v1
1 1
0 0
0 2
```

One move per line (`row column`), player 1 (`O`) always moves first, `#` starts a comment, CRLF line endings are accepted. Loading replays every move on a board and rejects occupied cells, out-of-board moves, moves after the match ended and files without the header, reporting the offending line.

### Example

```text
     0   1   2

     O | O | O   0
    -----------
     X | X |     1
    -----------
       |   |     2

Parabens! O jogador 1 venceu por linha!

Placar: Jogador 1 (O) 1 x 0 Jogador 2 (X) | empates: 0 | partidas: 1
```

## Tests

```bash
make test          # unit tests + end-to-end matches + fuzz corpus regression
make unit          # unit test programs only
make e2e           # scripted matches against the real binary
make sanitize      # everything again with ASan + UBSan
make fuzz          # libFuzzer, 30 s per target (FUZZ_TIME=60 to change; needs clang)
make coverage      # gcov line coverage of unit + e2e tests, fails below 90%
make lint          # cppcheck static analysis
```

- **`tests/test_tabuleiro.c`**: every winning line, both diagonals, winning-cell indices, draws, move validation, board mutation only on valid moves, and parsing edge cases (letters, missing/extra numbers, overflow, glued garbage like `1x`).
- **`tests/test_ia.c`**: seeded RNG, position values, immediate wins and blocks, corner opening answered with the centre, game-over handling, alpha-beta node budget, the exhaustive "never loses" proof and 1,200 simulated matches between levels (perfect vs perfect always draws, hard never loses to easy).
- **`tests/test_recursos.c`**: scoreboard and streaks, save/load round trip, accepted formats (comments, blank lines, CRLF), every replay error with its line number, CLI parsing (valid/invalid/combined options) and rendering with and without ANSI colors.
- **`tests/partidas.sh`**: 33 end-to-end matches - wins of each kind, draws, invalid input, every game mode, scoreboard across rounds, save then replay, interrupted matches, invalid replay files, exit codes and color handling.
- **Fuzzing** (`fuzz/`): `fuzz_entrada` (line parser; failed parses must not touch outputs, parsed moves must round-trip), `fuzz_historico` (replay files; anything accepted must be a legal match that survives save + reload) and `fuzz_ia` (the input is an arbitrary opponent strategy; the hard AI must never lose). The committed corpus is replayed on every build with any compiler via `fuzz/executar_corpus.c`; fuzzing already found one bug (an empty replay file reported line 0), now covered by a test and a corpus file.

Current line coverage is about 96% (`make coverage`).

## Project structure

```text
.
├── src/
│   ├── main.c          # terminal I/O, game modes and loop
│   ├── tabuleiro.c/.h  # board state and rules (pure logic)
│   ├── entrada.c/.h    # parsing of a typed line into numbers
│   ├── ia.c/.h         # computer opponent: negamax + alpha-beta, levels, seeded RNG
│   ├── placar.c/.h     # scoreboard across rounds
│   ├── historico.c/.h  # move history, save/replay text format
│   ├── opcoes.c/.h     # command-line options
│   └── tela.c/.h       # board and scoreboard rendering (ANSI colors)
├── tests/
│   ├── verifica.h        # tiny CHECK() helper shared by the unit tests
│   ├── test_tabuleiro.c  # board + input parsing
│   ├── test_ia.c         # AI, including the exhaustive proof
│   ├── test_recursos.c   # scoreboard, replay, options, rendering
│   └── partidas.sh       # end-to-end scripted matches
├── fuzz/
│   ├── fuzz_*.c          # libFuzzer targets
│   ├── executar_corpus.c # runs the corpus without libFuzzer
│   └── corpus/           # seed inputs per target
├── Makefile
└── .github/workflows/build.yml
```

## Concepts practiced

- 2D `char` array as game state, wrapped in a struct with a move counter
- Separating pure logic from I/O to make it testable
- Robust input handling with `fgets` + `strtol` instead of raw `scanf`
- Enums for results instead of magic numbers
- Game-tree search: minimax/negamax, alpha-beta pruning, depth-aware scoring
- Deterministic pseudo-random numbers (xorshift) for reproducible behavior
- Designing and validating a small file format, and fuzzing untrusted input
- Property-based testing (fuzz targets that assert invariants, not just "no crash")
- Automated testing, coverage gates, static analysis and CI for a small C program

## License

[MIT](LICENSE)
