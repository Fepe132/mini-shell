#!/bin/sh
# Testes automatizados do mini-shell: compara a saída com o resultado esperado.

SHELL_BIN="./mini-shell"
TMP=$(mktemp -d)
PASS=0
FAIL=0

check() {
    name="$1"; input="$2"; expected="$3"
    actual=$(printf '%s\n' "$input" | (cd "$TMP" && "$OLDPWD/$SHELL_BIN") 2>&1)
    if [ "$actual" = "$expected" ]; then
        PASS=$((PASS + 1)); echo "  ok    $name"
    else
        FAIL=$((FAIL + 1)); echo "  FALHA $name"
        echo "        esperado: $expected"
        echo "        obtido:   $actual"
    fi
}

echo "Rodando testes do mini-shell..."

check "comando simples"      "echo ola"                         "ola"
check "aspas duplas"         'echo "ola   mundo"'                "ola   mundo"
check "aspas simples"        "echo 'a|b'"                       "a|b"
check "pipe"                 "printf 'b\na\nc\n' | sort"        "$(printf 'a\nb\nc')"
check "pipe triplo"          "printf 'x\ny\nz\n' | grep -v y | wc -l" "2"
check "redireciona saida"    "$(printf 'echo teste > f.txt\ncat f.txt')" "teste"
check "append"               "$(printf 'echo a > g.txt\necho b >> g.txt\ncat g.txt')" "$(printf 'a\nb')"
check "redireciona entrada"  "$(printf 'echo zzz > h.txt\ncat < h.txt')" "zzz"
check "builtin cd e pwd"     "$(printf 'mkdir -p sub\ncd sub\npwd')" "$(cd "$TMP" && pwd -P)/sub"
check "history"              "$(printf 'echo 1\nhistory')"      "$(printf '1\n   1  echo 1\n   2  history')"
check "comando inexistente"  "comando_que_nao_existe"           "comando_que_nao_existe: comando não encontrado"
check "erro de sintaxe"      "ls |"                             "erro de sintaxe"
check "exit"                 "$(printf 'exit\necho nao_deve_rodar')" ""

rm -rf "$TMP"
echo
echo "$PASS passaram, $FAIL falharam"
[ "$FAIL" -eq 0 ]
