# Coloração em Grafos

Trabalho de Teoria e Aplicação em Grafos (C++): comparação de três heurísticas de coloração de vértices (**Sequencial/Gulosa**, **Welsh-Powell** e **DSATUR**) em grafos não completos e não orientados, avaliando qualidade da solução (número de cores) e esforço computacional (tempo de execução).

---

## Status

### Implementado
- `src/core/Coloring.hpp` — `struct Coloring { std::vector<int> cor; int num_cores; };`, tipo de retorno padrão de todas as heurísticas.
- `src/core/Validator.hpp/.cpp` — `Validator::validaColoracao(...)`, verifica se vértices adjacentes não compartilham a mesma cor.
- `src/heuristics/Greedy.hpp/.cpp` — `greedy(mat, n)`, heurística sequencial gulosa com lista de adjacência auxiliar.
- `src/heuristics/WelshPowell.hpp/.cpp` — `welshPowell(mat, n)`, ordenação decrescente de vértices por grau (Quicksort) e atribuição de cores.
- `src/heuristics/Dsatur.hpp/.cpp` — `dsatur(mat, n)`, escolhe a cada passo o vértice de maior saturação (empate: maior grau no subgrafo não colorido); tempo $O(n^2)$.
- `src/generator/RandomGraph.hpp/.cpp` — gerador `std::mt19937` com seed fixa (`gerar`, `seedParaInstancia`, `ehCompleto`, `calcularDensidade`), garantindo grafos simples, não orientados e não completos para `n >= 2`.
- `src/benchmark/Benchmark.hpp/.cpp` — cronometragem em microssegundos convertida para `ms` (`double`), validação automática via `Validator`, exibição formatada (`exibirResultado`) e cálculo da média aritmética (`calcularMedia` → `BenchmarkSummary`).
- `src/io/CsvWriter.hpp/.cpp` — escrita incremental via RAII (`CsvWriter::escrever`) com criação automática de diretórios e locale `"C"` (ponto decimal), além dos atalhos estáticos `escreverResultados` e `escreverResumo`.
- `tests/test_main.cpp` — suíte de testes unitários cobrindo `Validator`, `Greedy`, `WelshPowell`, `DSATUR`, `Benchmark`, `RandomGraph` e `CsvWriter` (`K3`, `C4`, `C5`, `P4` e casos de borda).

### Pendente
- [ ] `src/main.cpp` — executar o experimento completo (múltiplas dimensões, 10 instâncias por grupo e exportação para `results/`).
- [ ] `src/io/GraphIO.hpp/.cpp` e `data/practical_case/` — leitura e execução do caso prático.
- [ ] `scripts/plot_results.py` — geração dos gráficos e tabelas em `assets/graficos/`.
- [ ] `assets/relatorio/` e `assets/slides/` — relatório e apresentação.

> **Nota sobre `src/core/Graph.hpp/.cpp`:** mantido como stub. Todos os módulos atuais operam diretamente sobre matrizes de adjacência `std::vector<std::vector<int>>` e `int n` (pode ser usado futuramente como um `struct` caso o caso prático precise armazenar rótulos de vértices).

---

## Integração

Para integrar novas heurísticas ao `Benchmark`, basta seguir a assinatura `HeuristicFn` definida em `src/benchmark/Benchmark.hpp` (matriz de adjacência `0`/`1`, não orientada e sem laços):

```cpp
Coloring minhaHeuristica(std::vector<std::vector<int>>& mat, int n);
```

### Formato dos CSVs gerados (`CsvWriter`)

- **Resultados por instância** (`CsvWriter::escrever` / `escreverResultados`):
  ```
  n,densidade,instancia,heuristica,num_cores,tempo_ms
  ```
- **Resumo com médias** (`CsvWriter::escreverResumo`):
  ```
  n,densidade,heuristica,media_cores,media_tempo_ms
  ```

---

## Próximas Etapas (`main`, `GraphIO`, Caso Prático e `plot_results.py`)

### 1. `src/main.cpp` (experimento com 10 instâncias por dimensão)
Os módulos `RandomGraph`, `Benchmark` e `CsvWriter` já estão prontos para serem encadeados no `main.cpp`.

- **Importante:** execute compilando em modo **Release** (`-O2` no `Makefile` ou perfil `Release` no CLion/CMake) para não distorcer os tempos de CPU com verificações de debug.
- **Atenção ao `n` máximo:** matrizes `n x n` crescem em $O(n^2)$ de memória e tempo (`n = 10000` consome ~400 MB só na matriz e multiplica por 10 instâncias × 3 heurísticas).

### 2. `src/io/GraphIO.hpp/.cpp` (leitura de grafos em arquivo)
Todas as heurísticas e o `Validator` esperam uma matriz de adjacência `std::vector<std::vector<int>>` (`0`/`1`), não direcionada e sem laços (`mat[u][v] == mat[v][u] == 1` e `mat[u][u] == 0`, vértices indexados de `0` a `n - 1`).

- **Formato recomendado** (lista de arestas `.txt` ou `.col` simplificado):
  ```text
  # n m (número de vértices e arestas)
  5 4
  0 1
  1 2
  2 3
  3 4
  ```
- **API sugerida:**
  - `static std::vector<std::vector<int>> lerListaArestas(const std::string& caminho, int& n);`
  - Opcional: `static bool salvar(const std::string& caminho, const std::vector<std::vector<int>>& mat, int n);` caso queira salvar instâncias em `data/instances/`.

### 3. `data/practical_case/` (caso prático obrigatório)
Exemplos:
- **Alocação de horários de provas/disciplinas:** vértices = disciplinas, arestas = disciplinas que têm alunos/professores em comum, cores = horários disponíveis (objetivo: minimizar turnos).
- **Coloração de mapa (ex.: estados do Brasil / América do Sul):** vértices = regiões, arestas = fronteira comum, cores = tintas (muito visual para a apresentação).
- **Alocação de frequências/canais:** vértices = antenas ou roteadores próximos, arestas = interferência, cores = canais distintos.

Como integrar: salve o grafo de entrada em `data/practical_case/`, leia com `GraphIO`, execute `Benchmark::medirTempo(..., verbose = true)` para `Greedy`, `WelshPowell` e `DSATUR` e compare o total de cores obtido por cada uma.

### 4. `scripts/plot_results.py` (gráficos e tabelas em Python)
O C++ (`CsvWriter`) já exporta os dados prontos para o `pandas`:
- `results/benchmark.csv` → colunas `n,densidade,instancia,heuristica,num_cores,tempo_ms`
- `results/resumo.csv` → colunas `n,densidade,heuristica,media_cores,media_tempo_ms`

O que implementar:
1. Ler os CSVs de `results/` e agrupar por `(n, heuristica)` (ou separar um conjunto de gráficos por `densidade`, se testar múltiplas densidades), tirando a média de `tempo_ms` e `num_cores`.
2. **Gráfico 1 — Esforço computacional:** `tempo médio (ms) × n` (uma linha por heurística).
3. **Gráfico 2 — Qualidade da solução:** `nº médio de cores × n` (uma linha por heurística).
4. Salvar os gráficos (`.png`) e a tabela-resumo (`.csv`/`.md`) na pasta **`assets/graficos/`**.

---

## Compilar e rodar

Com Make:
    make          # compila em build/coloring
    make run      # executa o programa principal
    make test     # compila e executa os testes
    make clean

Com CMake:
    cmake -S . -B build/cmake
    cmake --build build/cmake
    ./build/cmake/coloring
    ctest --test-dir build/cmake --output-on-failure

---

## Fluxo dos dados

    RandomGraph (seed fixa) -> Benchmark (Greedy, WelshPowell, DSatur) -> CsvWriter -> results/*.csv
                                                                                            |
                                                           assets/graficos/ <- scripts/plot_results.py

## Gráficos
    pip install pandas matplotlib
    make plots

## Estrutura do Projeto

```bash
graph-coloring/
├── README.md
├── Makefile                          # build: make, make run, make test, make plots
├── CMakeLists.txt                    # alternativa ao Makefile (C++17)
├── .gitignore
│
├── src/                              # código-fonte (C++)
│   ├── main.cpp                      # ponto de entrada (TODO)
│   ├── core/                         # estruturas base e validador
│   │   ├── Graph.hpp/.cpp            # stub opcional
│   │   ├── Coloring.hpp              # struct Coloring 
│   │   └── Validator.hpp/.cpp        # Validator::validaColoracao
│   ├── heuristics/                   # uma heurística por arquivo
│   │   ├── Greedy.hpp/.cpp           # sequencial gulosa
│   │   ├── WelshPowell.hpp/.cpp      # Welsh-Powell
│   │   └── Dsatur.hpp/.cpp           # DSATUR
│   ├── generator/                    # grafos aleatórios (seed fixa)
│   │   └── RandomGraph.hpp/.cpp      # gerador G(n, p) não completo
│   ├── benchmark/                    # roda as heurísticas, mede tempo, calcula médias
│   │   └── Benchmark.hpp/.cpp        # Benchmark
│   └── io/                           # leitura/escrita de grafos e CSV
│       ├── GraphIO.hpp/.cpp          # (TODO)
│       └── CsvWriter.hpp/.cpp        # escrita incremental e em lote
│
├── tests/                            # testes unitários com grafos conhecidos
│   └── test_main.cpp                 # [ok]
│
├── data/
│   ├── instances/                    # grafos gerados 
│   └── practical_case/               # dados do caso prático
│
├── results/                          # CSVs do benchmark 
│
├── scripts/
│   └── plot_results.py               # CSV -> gráficos e tabelas (Python)
│
└── assets/                           
    ├── relatorio/                    # relatório
    ├── graficos/                     # gráficos gerados
    └── slides/                       # apresentação
```
