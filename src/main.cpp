#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "benchmark/Benchmark.hpp"
#include "core/Validator.hpp"
#include "generator/RandomGraph.hpp"
#include "heuristics/Greedy.hpp"
#include "heuristics/WelshPowell.hpp"
#include "io/CsvWriter.hpp"
#include "heuristics/Dsatur.hpp"

void executarCasoPratico(const std::vector<std::pair<std::string, HeuristicFn>>& heuristicas) {
    std::cout << "\n========================================\n";
    std::cout << "  CASO PRATICO: ALOCACAO DE DISCIPLINAS \n";
    std::cout << "========================================\n";

    const std::vector<std::string> disciplinas = {
        "Calculo I",
        "Teoria dos Grafos",
        "Arquitetura de Comp.",
        "Banco de Dados",
        "Estrutura de Dados",
        "Sistemas Operacionais",
        "Redes de Computadores",
        "Engenharia de Software"
    };

    const int n = static_cast<int>(disciplinas.size());
    std::vector<std::vector<int>> mat(n, std::vector<int>(n, 0));

    const std::vector<std::pair<int, int>> conflitos = {
        {0, 1}, {0, 2}, {0, 4},
        {1, 2}, {1, 3}, {1, 4},
        {2, 5}, {2, 6},
        {3, 4}, {3, 7},
        {4, 5},
        {5, 6}, {5, 7},
        {6, 7}
    };

    for (const auto& [u, v] : conflitos) {
        mat[u][v] = 1;
        mat[v][u] = 1;
    }

    for (const auto& [nome, fn] : heuristicas) {
        Coloring res = fn(mat, n);
        bool valida = Validator::validaColoracao(n, mat, res);

        std::cout << "\nHeuristica: " << nome
                  << " | Horarios necessarios: " << res.num_cores
                  << " | Valida: " << (valida ? "Sim" : "Nao") << "\n";

        for (int h = 0; h < res.num_cores; ++h) {
            std::cout << "  Horario " << (h + 1) << ": ";
            bool primeiro = true;
            for (int i = 0; i < n; ++i) {
                if (res.cor[i] == h) {
                    if (!primeiro) std::cout << ", ";
                    std::cout << disciplinas[i];
                    primeiro = false;
                }
            }
            std::cout << "\n";
        }
    }
}

int main() {
    const std::vector<int> dimensoes = {10, 50, 100, 250, 500, 1000, 2000};
    const double densidade = 0.5;
    const int numInstancias = 10;

    std::vector<std::pair<std::string, HeuristicFn>> heuristicas = {
        {"Greedy", greedy},
        {"WelshPowell", welshPowell},
        {"DSATUR", dsatur}
    };

    std::vector<BenchmarkResult> todosResultados;
    std::vector<BenchmarkSummary> todosResumos;
    bool houveInvalida = false;

    std::cout << "Iniciando benchmark (" << numInstancias
              << " instancias por dimensao, densidade = " << densidade
              << ", " << heuristicas.size() << " heuristicas)...\n\n";

    // Aquecimento para estabilizar caches, alocador e clock da CPU
    auto grafoWarmup = RandomGraph::gerar(100, densidade, 12345);
    volatile int descarte = 0;
    for (int w = 0; w < 5; ++w) {
        for (const auto& [nome, fn] : heuristicas) {
            Coloring resWarmup = fn(grafoWarmup, 100);
            descarte += resWarmup.num_cores;
        }
    }
    (void)descarte;

    for (int n : dimensoes) {
        std::cout << "Executando n = " << n << "...\n";

        std::vector<std::vector<BenchmarkResult>> lotePorHeuristica(heuristicas.size());

        for (int inst = 1; inst <= numInstancias; ++inst) {
            unsigned int seed = RandomGraph::seedParaInstancia(n, densidade, inst);
            auto grafo = RandomGraph::gerar(n, densidade, seed);

            // As três heurísticas rodam sobre o mesmo grafo
            for (size_t h = 0; h < heuristicas.size(); ++h) {
                const auto& [nome, fn] = heuristicas[h];

                BenchmarkResult res = Benchmark::medirTempo(
                    nome, fn, grafo, n, densidade, inst, false
                );

                if (!res.valida) {
                    houveInvalida = true;
                    std::cerr << "[ERRO] Coloracao invalida em " << nome
                              << " (n=" << n << ", instancia=" << inst << ")\n";
                }

                todosResultados.push_back(res);
                lotePorHeuristica[h].push_back(res);
            }
        }

        for (size_t h = 0; h < heuristicas.size(); ++h) {
            BenchmarkSummary resumo = Benchmark::calcularMedia(lotePorHeuristica[h]);
            todosResumos.push_back(resumo);
            std::cout << "  " << resumo.heuristica
                      << " -> media cores: " << resumo.media_cores
                      << " | media tempo: " << resumo.media_tempo_ms << " ms\n";
        }
    }

    const std::string caminhoBruto = "results/benchmark_resultados.csv";
    const std::string caminhoResumo = "results/benchmark_resumo.csv";

    if (CsvWriter::escreverResultados(caminhoBruto, todosResultados) &&
        CsvWriter::escreverResumo(caminhoResumo, todosResumos)) {
        std::cout << "\nCSVs salvos com sucesso em:\n"
                  << "  - " << caminhoBruto << "\n"
                  << "  - " << caminhoResumo << "\n";
    } else {
        std::cerr << "\nErro ao salvar os arquivos CSV.\n";
        return 1;
    }

    executarCasoPratico(heuristicas);

    return houveInvalida ? 1 : 0;
}
