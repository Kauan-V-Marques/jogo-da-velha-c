#!/usr/bin/env bash
# End-to-end tests: feed scripted matches into the game binary and check its output.
# Usage: tests/partidas.sh [path/to/binary]
set -euo pipefail

BIN="${1:-./jogo_da_velha}"
falhas=0

# jogar <name> <input> <expected...>   (an expected value starting with ! must NOT appear)
jogar() {
    local nome="$1" entrada="$2"; shift 2
    local saida
    saida="$(printf '%b' "$entrada" | timeout 5 "$BIN")" || {
        echo "FAIL $nome: exit code $?"; falhas=$((falhas + 1)); return
    }
    for esperado in "$@"; do
        if [[ "$esperado" == !* ]]; then
            if grep -qF -- "${esperado#!}" <<<"$saida"; then
                echo "FAIL $nome: unexpected '${esperado#!}'"; falhas=$((falhas + 1)); return
            fi
        elif ! grep -qF -- "$esperado" <<<"$saida"; then
            echo "FAIL $nome: missing '$esperado'"; falhas=$((falhas + 1)); return
        fi
    done
    echo "ok   $nome"
}

jogar "row win" '0 0\n1 0\n0 1\n1 1\n0 2\n2\n' "O jogador 1 venceu por linha"
jogar "column win (player 2)" '0 0\n0 1\n1 0\n1 1\n2 2\n2 1\n2\n' "O jogador 2 venceu por coluna"
jogar "main diagonal" '0 0\n0 1\n1 1\n0 2\n2 2\n2\n' "venceu na diag. principal"
jogar "anti-diagonal" '0 2\n0 0\n1 1\n0 1\n2 0\n2\n' "venceu na diag. secundaria"
jogar "draw after 9 moves" '0 0\n0 1\n0 2\n1 1\n1 0\n1 2\n2 1\n2 0\n2 2\n2\n' "sem ganhador" "!venceu"
jogar "win on the 9th move is not a draw" '0 0\n0 1\n0 2\n1 0\n1 1\n1 2\n2 1\n2 0\n2 2\n2\n' "O jogador 1 venceu na diag. principal" "!sem ganhador"
jogar "invalid input then EOF" 'a b\n0 0\nx\n' "Entrada invalida" "Entrada encerrada"
jogar "extra numbers on a line are rejected" '0 0 1\n' "Entrada invalida" "Entrada encerrada"
jogar "occupied and out of board" '0 0\n0 0\n5 1\n1 1\n2\n' "Essa casa ja esta ocupada" "Posicao fora do tabuleiro"
jogar "play again starts a fresh board" '0 0\n1 0\n0 1\n1 1\n0 2\n1\n0 0\n1 0\n0 1\n1 1\n0 2\n2\n' "O jogador 1 venceu por linha"
jogar "non-numeric answer to play again exits" '0 0\n1 0\n0 1\n1 1\n0 2\nsim\n' "venceu por linha"

if (( falhas > 0 )); then
    echo "$falhas end-to-end test(s) failed"
    exit 1
fi
echo "All end-to-end tests passed"
