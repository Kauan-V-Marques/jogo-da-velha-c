# Jogo da Velha em C

![Build](https://github.com/Kauan-V-Marques/jogo-da-velha-c/actions/workflows/build.yml/badge.svg)
![C](https://img.shields.io/badge/linguagem-C-A8B9CC?logo=c&logoColor=white)

Jogo da velha para dois jogadores no terminal, escrito em C puro. Foi um dos meus primeiros projetos na faculdade (2023), feito para praticar matrizes, laços e condicionais.

## Como funciona

- Tabuleiro 3x3 desenhado no terminal, com o número de cada linha e coluna
- Jogador 1 joga com `0` e jogador 2 com `X`
- A jogada é validada: posição fora do tabuleiro ou casa já ocupada é recusada com uma mensagem explicando o motivo
- Detecta vitória por linha, por coluna e nas duas diagonais, e empate depois de 9 jogadas
- No fim da partida, pergunta se você quer jogar de novo

## Exemplo

```text
     0   1   2

     0 | 0 | 0   0
    -----------
     X | X |     1
    -----------
       |   |     2

Parabens! O jogador 1 venceu por linha!
```

## Como compilar e jogar

```bash
gcc jogo_da_velha.c -o jogo_da_velha
./jogo_da_velha
```

No Windows (MinGW), troque o nome da saída para `jogo_da_velha.exe`.

Para jogar, digite a linha e a coluna separadas por espaço. Por exemplo, `1 2` marca a linha 1, coluna 2.

## Conceitos praticados

- Matriz `char[3][3]` para representar o tabuleiro
- Laços `for` e `do-while` (partida, validação da jogada e "jogar de novo")
- Condicionais compostas para checar as 8 combinações de vitória
- Validação de entrada do usuário

## Integração contínua

A cada push, o GitHub Actions compila o código com `-Wall -Wextra -Werror` e joga partidas automáticas: vitória, empate, entrada inválida e jogada em casa ocupada ou fora do tabuleiro.

---

<details>
<summary>English</summary>

### Tic-Tac-Toe in C

Two-player tic-tac-toe for the terminal, written in plain C. One of my first projects in college (2023), built to practice arrays, loops and conditionals.

- 3x3 board drawn in the terminal with row and column numbers
- Rejects moves outside the board or on an occupied cell, telling the player why
- Detects wins on rows, columns and both diagonals, plus draws
- Asks to play again at the end

Build and run:

```bash
gcc jogo_da_velha.c -o jogo_da_velha
./jogo_da_velha
```

Enter the row and column separated by a space (e.g. `1 2`). A GitHub Actions workflow builds the game with `-Wall -Wextra -Werror` and plays automated matches (win, draw, invalid input, occupied cell) on every push.

</details>
