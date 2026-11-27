# Lista de Lógica AB2 (2026.2) — Prof. Evandro Costa (versão C++)

Dois sistemas em C++17 (sem dependências externas) desenvolvidos com
assistência de LLM no estilo *pair programming*.

## Compilar e testar
```bash
make          # gera questao1, questao2 e testes
make test     # 49 testes
```
No Windows (MinGW), use `chcp 65001` no terminal para exibir os acentos e os símbolos ⊤ ⊥.

## Questão 1 — `questao1`
1. **Equivalência**: verificação algébrica (tabela de equivalências, com a lei usada em cada passo) e por tabela-verdade.
2. **FNC** e 3. **FND**: reescrita (eliminação de → e ↔, dupla negação, De Morgan, distributividade) + simplificação.
4. **SAT**: DPLL (propagação unitária, literal puro, decisão) sobre a FNC do item 2.

```bash
./questao1 equivalencia "P -> Q" "~Q -> ~P"
./questao1 fnc "(A & B) | C"
./questao1 fnd "(A | B) & C"
./questao1 sat "(A | B) & ~A & ~B"
./questao1            # menu interativo
```
Sintaxe: `~` não, `&` e, `|` ou, `->` implica, `<->` bicondicional (também aceita ¬ ∧ ∨ → ↔).

## Questão 2 — `questao2`
1. **Tradução** de argumento em português para lógica proposicional (baseada em regras).
2. **Dedução natural** com MP, MT, SH, SD, introdução e eliminação do &.
3. **Consequência lógica** pelos dois teoremas (`(P1&...&Pn) -> C` tautologia; `P1&...&Pn&~C` contradição).

```bash
./questao2 --arquivo exemplos/argumento1.txt
./questao2 --texto "Ou chove ou neva. Não chove. Logo, neva."
./questao2 --premissas "P -> Q" "P" --conclusao "Q"
```
Formato do texto: uma sentença por frase; a conclusão vem após "Logo," / "Portanto," / "Assim,".

## Arquivos
| Arquivo | Conteúdo |
|---|---|
| `logica.hpp` | tipos e declarações |
| `formula.cpp` | fórmulas, parser, avaliação, tabela-verdade |
| `normais.cpp` | equivalência algébrica, FNC, FND, SAT (DPLL) |
| `argumento.cpp` | tradução, dedução natural, consequência lógica |
| `questao1.cpp`, `questao2.cpp` | programas das duas questões |
| `testes.cpp` | testes automatizados |

## Limitações conhecidas
- Equivalência algébrica: se as formas normais diferem, o resultado é "inconclusivo" e vale a tabela-verdade.
- Dedução natural: busca restrita às 6 regras; não provar ≠ argumento inválido (o item iii decide). SD vale só em `P v Q, ~P ⊢ Q` (use `--sd-simetrico` para a forma simétrica).
- Tradutor: frases com palavras diferentes são átomos diferentes ("estudo" ≠ "eu estudo").

## Contribuições (humano × LLM)
| Parte | Quem |
|---|---|
| Arquitetura, ideias, assinaturas de funções, bibliotecas, testes, exemplos, Makefile e este README | **Claude (Anthropic)** |
| Enunciado, requisitos, escolha da linguagem (C++) e do estilo de código, execução e conferência dos resultados, decisões de projeto, código das questões 1 e 2 | **Levi Cavalcante Costa** — *(ajuste esta linha para refletir exatamente o que você fez)* |
