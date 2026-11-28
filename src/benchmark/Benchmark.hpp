#pragma once

#include <functional>
#include <string>
#include <vector>
#include "core/Coloring.hpp"

// Assinatura comum aceita pelo Benchmark (Greedy, WelshPowell, Dsatur)
using HeuristicFn = std::function<Coloring(std::vector<std::vector<int>>&, int)>;

// Resultado de uma única execução (alinha com as colunas do CSV)
struct BenchmarkResult {
    int n;
    double densidade;
    int instancia;
    std::string heuristica;
    int num_cores;
    double tempo_ms;
    bool valida;
};

// Média aritmética de um grupo de instâncias
struct BenchmarkSummary {
    int n;
    double densidade;
    std::string heuristica;
    double media_cores;
    double media_tempo_ms;
};

class Benchmark {
public:
    // Exibe a quantidade total de cores usadas na coloração
    static void exibirResultado(const std::vector<int>& cor);

    // Sobrecarga de conveniência para exibir diretamente o struct Coloring
    static void exibirResultado(const Coloring& resultado);

    // Cronometra a heurística, valida o resultado e exibe/retorna métricas de tempo
    static BenchmarkResult medirTempo(const std::string& nomeHeuristica,
                                      const HeuristicFn& heuristica,
                                      std::vector<std::vector<int>>& mat,
                                      int n,
                                      double densidade = 0.0,
                                      int instancia = 0,
                                      bool verbose = true);

    // Calcula a média aritmética de cores e tempo computacional de um lote de resultados
    static BenchmarkSummary calcularMedia(const std::vector<BenchmarkResult>& resultados);
};
