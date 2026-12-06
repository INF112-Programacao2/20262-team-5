#!/usr/bin/env bash

set -euo pipefail

cd "$(dirname "$0")/.."

EXECUTAVEL="./bin/f1_manager"
ENTRADA="in-out/input/input.txt"
SAIDA="in-out/output"

TEMP=$(mktemp -d)

# Remove os arquivos temporarios ao finalizar.
trap 'rm -rf "$TEMP"' EXIT

falhar() {
    echo "[FALHOU] $1"
    exit 1
}

aprovar() {
    echo "[OK] $1"
}

echo "===== TESTES DE INTEGRACAO HEADLESS ====="

make headless

[[ -x "$EXECUTAVEL" ]] || falhar "Executavel inexistente."

[[ -f "$ENTRADA" ]] || falhar "Arquivo de entrada inexistente."

cp "$ENTRADA" "$TEMP/input_original.txt"

# Testa a simulacao completa sem entrada pelo teclado.

timeout 120 "$EXECUTAVEL" \
    --mode season \
    --seed 42 \
    < /dev/null > "$TEMP/execucao.log"

[[ -s "$SAIDA/resultado.txt" ]] || \
    falhar "Arquivo de resultados vazio."

CORRIDAS=$(grep -c "^===== RESULTADO:" \
    "$SAIDA/resultado.txt" || true)

[[ "$CORRIDAS" -eq 24 ]] || \
    falhar "Esperadas 24 corridas, obtidas $CORRIDAS."

aprovar "Simulacao das 24 corridas."

[[ -s "$SAIDA/classificacao.txt" ]] || \
    falhar "Classificacao vazia."

aprovar "Geracao da classificacao."

# Verifica o determinismo da simulacao.

mkdir -p "$TEMP/primeira_execucao"

cp "$SAIDA/"*.txt "$TEMP/primeira_execucao/"

timeout 120 "$EXECUTAVEL" \
    --mode season \
    --seed 42 \
    < /dev/null > "$TEMP/segunda_execucao.log"

for arquivo in "$TEMP/primeira_execucao/"*.txt; do
    nome=$(basename "$arquivo")

    cmp -s "$arquivo" "$SAIDA/$nome" || \
        falhar "Resultado nao deterministico: $nome"
done

aprovar "Resultados identicos com a mesma semente."

# Verifica a preservacao da entrada personalizada.

cmp -s "$ENTRADA" "$TEMP/input_original.txt" || \
    falhar "O arquivo de entrada foi alterado."

aprovar "Arquivo de entrada preservado."

# Executa o modo aleatorio com diferentes sementes.

for semente in 1 10 42 100 2026; do

    timeout 120 "$EXECUTAVEL" \
        --mode random \
        --seed "$semente" \
        < /dev/null > "$TEMP/random_$semente.log"

    aprovar "Modo aleatorio com semente $semente."

done

# Verifica a rejeicao de argumentos invalidos.

if "$EXECUTAVEL" --mode invalido > /dev/null 2>&1; then
    falhar "Modo invalido foi aceito."
fi

aprovar "Rejeicao de modo invalido."

if "$EXECUTAVEL" --seed -1 > /dev/null 2>&1; then
    falhar "Semente invalida foi aceita."
fi

aprovar "Rejeicao de semente invalida."

if "$EXECUTAVEL" --input "$TEMP/inexistente.txt" \
    > /dev/null 2>&1; then
    falhar "Arquivo inexistente foi aceito."
fi

aprovar "Rejeicao de arquivo inexistente."

cmp -s "$ENTRADA" "$TEMP/input_original.txt" || \
    falhar "O arquivo de entrada foi alterado."

aprovar "Preservacao da entrada apos os testes."

echo ""
echo "TODOS OS TESTES HEADLESS FORAM APROVADOS."