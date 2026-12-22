#!/usr/bin/env bash
# End-to-end tests: feed scripted matches into the game binary and check its output.
# Usage: tests/partidas.sh [path/to/binary]
set -euo pipefail

BIN="${1:-./jogo_da_velha}"
falhas=0
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

# Command-line arguments and expected exit code for the next `jogar` calls.
ARGS=()
CODIGO=0

# jogar <name> <input> <expected...>   (an expected value starting with ! must NOT appear)
# Output checked is stdout + stderr.
jogar() {
    local nome="$1" entrada="$2"; shift 2
    local saida codigo=0
    saida="$(printf '%b' "$entrada" | timeout 10 "$BIN" "${ARGS[@]+"${ARGS[@]}"}" 2>&1)" || codigo=$?
    if (( codigo != CODIGO )); then
        echo "FAIL $nome: exit code $codigo (expected $CODIGO)"; falhas=$((falhas + 1)); return
    fi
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

# ---------- computer opponent ----------
TODAS='0 0\n0 1\n0 2\n1 0\n1 1\n1 2\n2 0\n2 1\n2 2\n'
for semente in 1 2 3 4 5; do
    ARGS=(--modo pvc --semente "$semente")
    jogar "hard AI does not lose to a scripted human (seed $semente)" "$TODAS" \
        "Computador (X) jogou" "Placar: Voce (O)" "!Voce (O) venceu"
done

ARGS=(-m pvc --ia-comeca --semente 9)
jogar "--ia-comeca lets the computer open as player 1" "$TODAS" "Computador (O) jogou" "Placar: Computador (O)"

for semente in 11 12 13; do
    ARGS=(-m cvc --semente "$semente")
    jogar "perfect vs perfect is a draw (seed $semente)" '' "Computador 1 (O) jogou" "sem ganhador" "!venceu"
done

ARGS=(-m cvc -n facil --semente 21)
jogar "easy computers finish a legal match" '' "Placar: Computador 1 (O)" "!Essa casa"

ARGS=(-m pvc -n medio --semente 4)
jogar "medium AI blocks a threat, then takes the win" '0 0\n0 1\n2 2\n1 0\n2 0\n1 2\n' "Computador (X) jogou 0 2" "Computador (X) venceu na diag. secundaria"

# ---------- scoreboard ----------
ARGS=()
jogar "scoreboard accumulates across rounds" '0 0\n1 0\n0 1\n1 1\n0 2\n1\n0 0\n1 0\n0 1\n1 1\n0 2\n2\n' \
    "Placar: Jogador 1 (O) 1 x 0 Jogador 2 (X) | empates: 0 | partidas: 1" \
    "Placar: Jogador 1 (O) 2 x 0 Jogador 2 (X) | empates: 0 | partidas: 2" \
    "Jogador 1 esta em sequencia de 2 vitorias"

# ---------- save and replay ----------
ARGS=(--salvar "$TMP/partida.txt")
jogar "--salvar writes the match" '0 0\n1 0\n0 1\n1 1\n0 2\n2\n' "Partida gravada em" "(5 jogadas)"
ARGS=(--replay "$TMP/partida.txt")
jogar "--replay shows every move and the result" '' "Replay de" "Jogada 5: jogador 1 (O) em 0 2" \
    "Resultado: o jogador 1 venceu por linha."

ARGS=(--salvar "$TMP/interrompida.txt")
jogar "EOF mid-match still saves the moves" '1 1\n0 0\n' "Partida gravada em" "Entrada encerrada"
ARGS=(--replay "$TMP/interrompida.txt")
jogar "replay of an unfinished match" '' "Jogada 2: jogador 2 (X) em 0 0" "partida interrompida"

printf '# jogo-da-velha replay v1\n0 0\n0 0\n' > "$TMP/ruim.txt"
ARGS=(--replay "$TMP/ruim.txt"); CODIGO=1
jogar "invalid replay is rejected with the line number" '' "Replay invalido" "(linha 3)" "casa ocupada"
ARGS=(--replay "$TMP/nao-existe.txt")
jogar "missing replay file" '' "Nao foi possivel ler"

# ---------- command line and colors ----------
ARGS=(--modo xyz); CODIGO=2
jogar "unknown mode exits with usage" '' "modo invalido" "Uso: jogo_da_velha"
ARGS=(--ajuda); CODIGO=0
jogar "--ajuda prints usage" '' "--modo pvp|pvc|cvc" "!JOGADOR 1"

ESC=$'\033['
ARGS=()
jogar "piped output has no ANSI colors by default" '0 0\n' "!$ESC"
ARGS=(--cor)
jogar "--cor forces ANSI colors" '0 0\n' "$ESC"
ARGS=()

if (( falhas > 0 )); then
    echo "$falhas end-to-end test(s) failed"
    exit 1
fi
echo "All end-to-end tests passed"
