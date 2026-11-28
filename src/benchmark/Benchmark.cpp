#include "benchmark/Benchmark.hpp"

#include <algorithm>
#include <chrono>
#include <iostream>
#include "core/Validator.hpp"

// Exibe a quantidade total de cores usadas na coloração
void Benchmark::exibirResultado(const std::vector<int>& cor) {
    std::cout << "\n==============================\n";
    std::cout << "      RESULTADO DA COLORACAO   \n";
    std::cout << "==============================\n";

    // Como as cores começam em 0, o total de cores distintas é (maior_cor + 1)
    if (!cor.empty()) {
        auto max_cor_it = std::max_element(cor.begin(), cor.end());
        int total_cores = *max_cor_it + 1;

        std::cout << "------------------------------\n";
        std::cout << "Total de cores utilizadas: " << total_cores << "\n";
        std::cout << "==============================\n";
    }
}

void Benchmark::exibirResultado(const Coloring& resultado) {
    exibirResultado(resultado.cor);
}

// Cronometra a heurística, valida o resultado e exibe
BenchmarkResult Benchmark::medirTempo(const std::string& nomeHeuristica,
                                      const HeuristicFn& heuristica,
                                      std::vector<std::vector<int>>& mat,
                                      int n,
                                      double densidade,
                                      int instancia,
                                      bool verbose) {
    auto inicio = std::chrono::high_resolution_clock::now();
    Coloring resultado = heuristica(mat, n);
    auto fim = std::chrono::high_resolution_clock::now();

    auto duracao_ms = std::chrono::duration_cast<std::chrono::milliseconds>(fim - inicio);
    auto duracao_us = std::chrono::duration_cast<std::chrono::microseconds>(fim - inicio);
    double tempo_ms = static_cast<double>(duracao_us.count()) / 1000.0;

    bool valida = Validator::validaColoracao(n, mat, resultado);

    if (verbose) {
        if (valida) {
            std::cout << "Tudo certo!\n";
            std::cout << "Heuristica: " << nomeHeuristica << "\n";
            std::cout << "Tamanho: " << n << std::endl;
            exibirResultado(resultado.cor);
            std::cout << "\n------------------------------\n";
            std::cout << "Tempo de execucao: " << duracao_ms.count() << " ms ("
                      << duracao_us.count() << " microssegundos)\n";
            std::cout << "------------------------------\n";
        } else {
            std::cout << "A coloracao falhou!\n";
        }
    }

    return BenchmarkResult{
        n,
        densidade,
        instancia,
        nomeHeuristica,
        resultado.num_cores,
        tempo_ms,
        valida
    };
}

BenchmarkSummary Benchmark::calcularMedia(const std::vector<BenchmarkResult>& resultados) {
    if (resultados.empty()) {
        return BenchmarkSummary{0, 0.0, "", 0.0, 0.0};
    }

    double soma_cores = 0.0;
    double soma_tempo_ms = 0.0;

    for (const auto& res : resultados) {
        soma_cores += res.num_cores;
        soma_tempo_ms += res.tempo_ms;
    }

    double total = static_cast<double>(resultados.size());
    return BenchmarkSummary{
        resultados.front().n,
        resultados.front().densidade,
        resultados.front().heuristica,
        soma_cores / total,
        soma_tempo_ms / total
    };
}
