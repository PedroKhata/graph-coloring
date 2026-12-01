# Coloração em Grafos

Trabalho computacional da disciplina **Teoria e Aplicação em Grafos** (Departamento de Computação — **UFPI**, Prof. Dr. Antonio Costa de Oliveira), desenvolvido em **C++17** e **Python**. O projeto implementa, valida e compara três heurísticas construtivas clássicas de coloração própria de vértices (**Sequencial Gulosa / Greedy**, **Welsh-Powell** e **DSATUR**) em grafos simples, não orientados e estritamente não completos, avaliando a **qualidade da solução** (número médio de cores) e o **esforço computacional** (tempo médio de CPU), além de resolver um caso prático de **alocação de horários de disciplinas**.

---

## Equipe

- **Emanuel Mendes Cardoso**
- **Filipe Oliveira Aguiar**
- **Hudson Iago Castro Rego**
- **João Pedro Oliveira**

---

## Arquitetura e Módulos Implementados

- `src/main.cpp` — ponto de entrada principal: executa a rotina de aquecimento (*warm-up*) da CPU/cache, roda o benchmark nas dimensões $n \in \{10, 50, 100, 250, 500, 1000, 2000\}$ com densidade $p = 0{,}5$ e $10$ instâncias por dimensão ($210$ execuções), valida todas as colorações, exporta os CSVs e executa o caso prático de **Alocação de Disciplinas** ($8$ disciplinas e $14$ conflitos).
- `src/core/Coloring.hpp` — `struct Coloring { std::vector<int> cor; int num_cores; };`, estrutura de retorno padronizada de todas as heurísticas.
- `src/core/Validator.hpp/.cpp` — `Validator::validaColoracao(...)`, verifica formalmente em $O(n^2)$ se todos os vértices foram coloridos, se vértices adjacentes possuem cores distintas e se `num_cores` é consistente.
- `src/heuristics/Greedy.hpp/.cpp` — `greedy(mat, n)`, heurística sequencial gulosa com conversão prévia para lista de vizinhos e vetor auxiliar de cores proibidas em $O(1)$.
- `src/heuristics/WelshPowell.hpp/.cpp` — `welshPowell(mat, n)`, ordenação decrescente dos vértices por grau via *Quicksort* e preenchimento orientado a classes de cor.
- `src/heuristics/Dsatur.hpp/.cpp` — `dsatur(mat, n)`, escolha dinâmica do vértice não colorido de maior grau de saturação (com desempate pelo maior grau no subgrafo não colorido) em $O(n^2)$.
- `src/generator/RandomGraph.hpp/.cpp` — gerador aleatório $G(n, p)$ baseado em `std::mt19937` com sementes determinísticas (`std::seed_seq`), garantindo grafos simples, não orientados e estritamente não completos ($m < \binom{n}{2}$) para $n \ge 2$.
- `src/benchmark/Benchmark.hpp/.cpp` — cronometragem isolada das heurísticas (`std::chrono::steady_clock`, em milissegundos), validação automática via `Validator` e consolidação das médias aritméticas (`BenchmarkSummary`).
- `src/io/CsvWriter.hpp/.cpp` — escrita incremental e em lote via RAII com criação automática de diretórios e formatação numérica padronizada (`std::locale::classic()`).
- `tests/test_main.cpp` — suíte de testes unitários cobrindo `Validator`, grafos canônicos ($K_3$, $C_4$, $C_5$, $P_4$, exemplo clássico de DSATUR e grafo coroa), invariantes em grafos aleatórios ($\text{cores} \le \Delta(G) + 1$), `Benchmark`, `RandomGraph` e `CsvWriter`.
- `scripts/plot_results.py` — pós-processamento de `results/benchmark_resultados.csv` com `pandas` e `matplotlib`, gerando as tabelas consolidadas (`results/tabela_resumo.csv` e `results/tabela_resumo.md`) e os gráficos em 300 DPI (tempo médio em **escala log-log** e média de cores em escala linear).

> **Nota de arquitetura:** Todos os módulos operam diretamente sobre matrizes de adjacência simétricas `std::vector<std::vector<int>>` (`0`/`1`, sem laços) e `int n`, dispensando estruturas de objeto para o grafo e leitura externa de arquivos.

---

## Compilar e Executar

### Com Make
```bash
make          # compila o projeto em build/coloring
make run      # executa o benchmark (com warm-up) e o caso prático
make test     # compila e executa a suíte de testes unitários
make plots    # gera os gráficos e tabelas resumo via Python
make clean    # remove os binários compilados
```

### Com CMake
```bash
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake
./build/cmake/coloring
ctest --test-dir build/cmake --output-on-failure
```

> **Recomendação:** Para medições de desempenho consistentes, compile sempre com otimizações ativadas (`-O2` no `Makefile` ou `-DCMAKE_BUILD_TYPE=Release` no CMake).

---

## Fluxo de Dados e Saídas

```text
RandomGraph (seed fixa) ──► Warm-up ──► Benchmark (Greedy, WelshPowell, DSATUR) ──► CsvWriter
                                                                                        │
        ┌───────────────────────────────────────────────────────────────────────────────┘
        ▼
results/benchmark_resultados.csv
results/benchmark_resumo.csv
        │
        ▼  (python3 scripts/plot_results.py)
results/tabela_resumo.csv
results/tabela_resumo.md
assets/graficos/tempo_medio_por_n.png   (escala log-log)
assets/graficos/cores_medias_por_n.png  (escala linear)
```

### Dependências para os Gráficos
```bash
pip install pandas matplotlib
```

---

## Estrutura do Projeto

```text
graph-coloring/
├── README.md
├── Makefile                          # build: make, make run, make test, make plots
├── CMakeLists.txt                    # alternativa ao Makefile (C++17)
├── .gitignore
│
├── src/                              # código-fonte (C++17)
│   ├── main.cpp                      # warm-up, benchmark experimental e caso prático
│   ├── core/                         # estruturas base e validador
│   │   ├── Coloring.hpp              # struct Coloring
│   │   └── Validator.hpp/.cpp        # Validator::validaColoracao
│   ├── heuristics/                   # implementação das heurísticas
│   │   ├── Greedy.hpp/.cpp           # sequencial gulosa
│   │   ├── WelshPowell.hpp/.cpp      # Welsh-Powell (Quicksort por grau)
│   │   └── Dsatur.hpp/.cpp           # DSATUR (Brélaz, 1979)
│   ├── generator/                    # geração de instâncias
│   │   └── RandomGraph.hpp/.cpp      # gerador G(n, p) não completo
│   ├── benchmark/                    # cronometragem e médias
│   │   └── Benchmark.hpp/.cpp        # Benchmark::medirTempo e calcularMedia
│   └── io/                           # persistência de resultados
│       └── CsvWriter.hpp/.cpp        # exportação de CSVs via RAII
│
├── tests/                            # testes unitários
│   └── test_main.cpp                 # validação de algoritmos e módulos
│
├── results/                          # CSVs e tabelas geradas
│   ├── benchmark_resultados.csv      # dados brutos (70 instâncias × 3 heurísticas)
│   ├── benchmark_resumo.csv          # médias calculadas em C++
│   ├── tabela_resumo.csv             # médias consolidadas em Python
│   └── tabela_resumo.md              # tabela formatada em Markdown
│
├── scripts/
│   └── plot_results.py               # geração de tabelas e gráficos (300 DPI)
│
└── assets/
    ├── relatorio/                    # relatório técnico em LaTeX
    ├── graficos/                     # gráficos PNG (tempo log-log e cores por n)
    └── slides/                       # apresentação do trabalho em LaTeX (Beamer)
```