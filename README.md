# 🐚 mini-shell

Um interpretador de comandos Unix (tipo um `bash` simplificado) escrito do zero em **C**, usando as chamadas de sistema POSIX `fork`, `execvp`, `pipe`, `dup2` e `waitpid`.

![C](https://img.shields.io/badge/C-11-A8B9CC?style=for-the-badge&logo=c&logoColor=white)
![Linux](https://img.shields.io/badge/Linux-POSIX-FCC624?style=for-the-badge&logo=linux&logoColor=black)
![Testes](https://img.shields.io/badge/testes-13%20passando-22c55e?style=for-the-badge)

## ✨ Recursos

| Recurso | Exemplo |
|---|---|
| Execução de programas | `ls -la /tmp` |
| Pipes encadeados | `cat log.txt \| grep erro \| wc -l` |
| Redirecionar saída | `ls > arquivos.txt` |
| Acrescentar ao arquivo | `echo nova linha >> notas.txt` |
| Redirecionar entrada | `sort < nomes.txt` |
| Aspas simples e duplas | `echo "olá   mundo"` |
| Builtins | `cd`, `pwd`, `history`, `help`, `exit` |
| Ctrl+C | encerra só o processo em execução, não o shell |

## 🚀 Como rodar

Precisa de Linux, macOS ou WSL com `gcc` e `make`.

```bash
git clone https://github.com/Fepe132/mini-shell.git
cd mini-shell
make
./mini-shell
```

```text
mini-shell:/home/felipe$ printf 'banana\nmaçã\nabacaxi\n' | sort | head -2
abacaxi
banana
mini-shell:/home/felipe$ echo "salvo no arquivo" > teste.txt
mini-shell:/home/felipe$ cat < teste.txt
salvo no arquivo
mini-shell:/home/felipe$ exit
até mais!
```

## 🧪 Testes

```bash
make test
```

O script `tests/run_tests.sh` executa 13 cenários (pipes, redirecionamentos, aspas, builtins e erros de sintaxe) e compara a saída com o resultado esperado.

## 🧠 Como funciona

```
linha digitada ──► parser (tokens) ──► Pipeline [cmd1 | cmd2 | ...] ──► executor
```

1. **Parser** (`src/parser.c`): quebra a linha em tokens (palavras, `|`, `<`, `>`, `>>`), respeitando aspas, e monta uma estrutura `Pipeline` com um `Command` para cada trecho entre pipes.
2. **Builtins** (`src/main.c`): comandos como `cd` precisam rodar no próprio processo do shell (um processo filho não consegue mudar o diretório do pai), por isso são tratados antes do `fork`.
3. **Executor**: para cada comando do pipeline, cria um `pipe()`, faz `fork()` e, no filho, usa `dup2()` para ligar a saída de um comando à entrada do próximo. Depois aplica os redirecionamentos de arquivo e chama `execvp()`. O pai espera todos os filhos com `waitpid()`.

## 📁 Estrutura

```
mini-shell/
├── src/
│   ├── main.c      # loop principal, builtins e execução de pipelines
│   ├── parser.c    # tokenizador e parser da linha de comando
│   └── parser.h
├── tests/
│   └── run_tests.sh
└── Makefile
```

## 📚 Conceitos praticados

Processos e chamadas de sistema · descritores de arquivo · comunicação entre processos (pipes) · sinais · análise léxica · gerenciamento de memória em C

---

Feito por **Luís Felipe** · [LinkedIn](https://www.linkedin.com/in/felipe-guimar%C3%A3es-449a1723b)
