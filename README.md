# Tic-Tac-Toe in C

![Build](https://github.com/Kauan-V-Marques/jogo-da-velha-c/actions/workflows/build.yml/badge.svg)
![C](https://img.shields.io/badge/language-C99-A8B9CC?logo=c&logoColor=white)

Two-player tic-tac-toe (*jogo da velha*) for the terminal, written in plain C99. It started as one of my first college projects (2023) to practice arrays, loops and conditionals, and was later refactored into testable modules with unit tests, end-to-end tests and CI.

> The in-game prompts are in Portuguese (the original audience); code, tests and docs are in English.

## Features

- 3x3 board drawn in the terminal with row and column indices
- Player 1 plays `O`, player 2 plays `X`
- Line-based input validation: non-numeric input, a missing number or extra tokens (`1 2 3`) are rejected without breaking the game
- Moves outside the board or on an occupied cell are refused with a message explaining why
- Detects wins on rows, columns and both diagonals, and draws after 9 moves (a win on the 9th move is still a win)
- "Play again" loop; end of input (Ctrl+D / EOF) exits cleanly

## Stack

| Area | Tooling |
| --- | --- |
| Language | C99, standard library only |
| Build | GNU Make, `-Wall -Wextra -Werror -pedantic -Wshadow -Wconversion` |
| Tests | Self-contained unit test runner (no framework) + Bash end-to-end matches |
| Quality | AddressSanitizer + UndefinedBehaviorSanitizer |
| CI | GitHub Actions, gcc and clang matrix |

## Architecture

The game logic has no I/O, so it can be tested directly; `main.c` only handles the terminal.

```mermaid
flowchart LR
    U[Player / stdin] -->|line of text| M[main.c<br/>game loop and rendering]
    M -->|"interpretar_jogada()"| E[entrada.c<br/>input parsing]
    M -->|"tabuleiro_jogar()<br/>tabuleiro_vitoria()"| T[tabuleiro.c<br/>board rules]
    UT[tests/test_tabuleiro.c] --> E
    UT --> T
    E2E[tests/partidas.sh] -->|scripted matches| M
```

## How to build and play

```bash
make          # builds ./jogo_da_velha
make run      # builds and starts a game
```

Type the row and column separated by a space, e.g. `1 2` marks row 1, column 2.

Without Make: `gcc -std=c99 -o jogo_da_velha src/*.c`. On Windows (MinGW) the output is `jogo_da_velha.exe`.

### Example

```text
     0   1   2

     O | O | O   0
    -----------
     X | X |     1
    -----------
       |   |     2

Parabens! O jogador 1 venceu por linha!
```

## Tests

```bash
make test       # unit tests + end-to-end matches
make unit       # board rules and input parsing only
make e2e        # scripted matches against the real binary
make sanitize   # everything again with ASan + UBSan
```

- **Unit tests** (`tests/test_tabuleiro.c`): every winning line, both diagonals, draws, empty board, move validation, board mutation only on valid moves, and parsing edge cases (letters, missing/extra numbers, overflow, glued garbage like `1x`).
- **End-to-end tests** (`tests/partidas.sh`): wins of each kind, draw, win on the last move, invalid input, occupied/out-of-board cells, "play again" and EOF handling.

## Project structure

```text
.
├── src/
│   ├── main.c          # terminal I/O, rendering and game loop
│   ├── tabuleiro.c/.h  # board state and rules (pure logic)
│   └── entrada.c/.h    # parsing of a typed line into numbers
├── tests/
│   ├── test_tabuleiro.c  # unit tests
│   └── partidas.sh       # end-to-end scripted matches
├── Makefile
└── .github/workflows/build.yml
```

## Concepts practiced

- 2D `char` array as game state, wrapped in a struct with a move counter
- Separating pure logic from I/O to make it testable
- Robust input handling with `fgets` + `strtol` instead of raw `scanf`
- Enums for results instead of magic numbers
- Automated testing and CI for a small C program
