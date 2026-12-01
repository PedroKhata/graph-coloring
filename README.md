# Coloração em Grafos

Trabalho de Teoria e Aplicação em Grafos (C++17): implementação e análise comparativa de três heurísticas de coloração de vértices (**Sequencial Gulosa / Greedy**, **Welsh-Powell** e **DSATUR**) em grafos não completos e não orientados, avaliando a qualidade da solução (número de cores) e o esforço computacional (tempo de execução), além da aplicação a um caso prático de alocação de horários de disciplinas.

---

## Status do Projeto

### Implementado
- `src/main.cpp` — ponto de entrada principal: executa o benchmark completo nas dimensões $n \in \{10, 50, 100, 250, 500, 1000, 2000\}$ com densidade $0{,}5$ e $10$ instâncias por dimensão, valida as colorações, exporta os CSVs e executa o caso prático de **Alocação de Disciplinas** ($8$ disciplinas e $14$ conflitos).
- `src/core/Coloring.hpp` — `struct Coloring { std::vector<int> cor; int num_cores; };`, tipo de retorno padronizado de todas as heurísticas.
- `src/core/Validator.hpp/.cpp` — `Validator::validaColoracao(...)`, verifica se todos os vértices foram coloridos, se vértices adjacentes não compartilham a mesma cor e se `num_cores` é consistente.
- `src/heuristics/Greedy.hpp/.cpp` — `greedy(mat, n)`, heurística sequencial gulosa com lista de vizinhos auxiliar e vetor de cores bloqueadas.
- `src/heuristics/WelshPowell.hpp/.cpp` — `welshPowell(mat, n)`, ordenação decrescente de vértices por grau (Quicksort) e coloração por classes de cor.
- `src/heuristics/Dsatur.hpp/.cpp` — `dsatur(mat, n)`, escolha dinâmica do vértice não colorido de maior grau de saturação (desempate pelo maior grau no subgrafo não colorido); complexidade $O(n^2)$.
- `src/generator/RandomGraph.hpp/.cpp` — gerador aleatório $G(n, p)$ baseado em `std::mt19937` com sementes determinísticas (`std::seed_seq`), garantindo grafos simples, não orientados e estritamente não completos para $n \ge 2$.
- `src/benchmark/Benchmark.hpp/.cpp` — medição isolada do tempo de execução das heurísticas (`std::chrono::steady_clock`, em milissegundos), validação automática via `Validator` e cálculo da média aritmética por grupo de instâncias (`BenchmarkSummary`).
- `src/io/CsvWriter.hpp/.cpp` — escrita incremental e em lote via RAII com criação automática de diretórios e formatação numérica padrão (`std::locale::classic()`).
- `tests/test_main.cpp` — suíte de testes unitários cobrindo `Validator`, casos conhecidos (`K3`, `C4`, `C5`, `P4`, exemplo do slide DSATUR e grafo coroa), propriedades em grafos aleatórios, `Benchmark`, `RandomGraph` e `CsvWriter`.
- `scripts/plot_results.py` — leitura de `results/benchmark_resultados.csv`, agregação das médias por `(n, heuristica)`, geração das tabelas resumo (`results/tabela_resumo.csv` e `results/tabela_resumo.md`) e plotagem dos gráficos em `assets/graficos/`.

### Pendente
- [ ] `assets/relatorio/` — finalização do relatório técnico em LaTeX.
- [ ] `assets/slides/` — preparação da apresentação do trabalho em sala de aula.
- [ ] Remoção dos *stubs* não utilizados (`src/core/Graph.hpp/.cpp` e `src/io/GraphIO.hpp/.cpp`).

> **Nota de arquitetura:** Todos os módulos operam diretamente sobre matrizes de adjacência simétricas `std::vector<std::vector<int>>` (`0`/`1`, sem laços) e `int n`, dispensando estruturas de objeto para o grafo e leitura externa de arquivos.

---

## Compilar e Executar

### Com Make
```bash
make          # compila o projeto em build/coloring
make run      # executa o benchmark e o caso prático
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
RandomGraph (seed fixa) ──► Benchmark (Greedy, WelshPowell, DSATUR) ──► CsvWriter
                                                                            │
        ┌───────────────────────────────────────────────────────────────────┘
        ▼
results/benchmark_resultados.csv
results/benchmark_resumo.csv
        │
        ▼  (python3 scripts/plot_results.py)
results/tabela_resumo.csv
results/tabela_resumo.md
assets/graficos/tempo_medio_por_n.png
assets/graficos/cores_medias_por_n.png

```

### Dependências para Gráficos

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
│   ├── main.cpp                      # benchmark experimental e caso prático
│   ├── core/                         # estruturas base e validador
│   │   ├── Coloring.hpp              # struct Coloring
│   │   ├── Validator.hpp/.cpp        # Validator::validaColoracao
│   │   └── Graph.hpp/.cpp            # stub não utilizado (a remover)
│   ├── heuristics/                   # implementação das heurísticas
│   │   ├── Greedy.hpp/.cpp           # sequencial gulosa
│   │   ├── WelshPowell.hpp/.cpp      # Welsh-Powell (Quicksort por grau)
│   │   └── Dsatur.hpp/.cpp           # DSATUR (Brélaz, 1979)
│   ├── generator/                    # geração de instâncias
│   │   └── RandomGraph.hpp/.cpp      # gerador G(n, p) não completo
│   ├── benchmark/                    # cronometragem e médias
│   │   └── Benchmark.hpp/.cpp        # Benchmark::medirTempo e calcularMedia
│   └── io/                           # persistência de resultados
│       ├── CsvWriter.hpp/.cpp        # exportação de CSVs
│       └── GraphIO.hpp/.cpp          # stub não utilizado (a remover)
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
    ├── relatorio/                    # relatório técnico
    ├── graficos/                     # gráficos PNG (tempo e cores por n)
    └── slides/                       # apresentação do trabalho

```
