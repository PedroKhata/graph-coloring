#include "generator/RandomGraph.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>

namespace {
// Garante uma probabilidade válida em [0.0, 1.0]
double limitarDensidade(double densidade) {
    return std::clamp(densidade, 0.0, 1.0);
}
}

// Gera uma matriz de adjacência n x n
std::vector<std::vector<int>> RandomGraph::gerar(int n, double densidade, unsigned int seed) {
    if (n <= 0) {
        return {};
    }

    double p = limitarDensidade(densidade);
    std::mt19937 rng(seed);
    std::bernoulli_distribution dist(p);

    // Cria matriz de adjacência n x n inicializada com 0
    std::vector<std::vector<int>> mat(n, std::vector<int>(n, 0));
    long long arestas = 0;

    // Gera arestas aleatórias (grafo não direcionado, sem laços na diagonal)
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (dist(rng)) {
                mat[i][j] = 1;
                mat[j][i] = 1;
                ++arestas;
            }
        }
    }

    // Garante que o grafo gerado nunca seja completo
    long long maxArestas = static_cast<long long>(n) * (n - 1) / 2;
    if (n >= 2 && arestas == maxArestas) {
        std::uniform_int_distribution<int> distVertice(0, n - 1);
        std::uniform_int_distribution<int> distDeslocamento(1, n - 1);
        int u = distVertice(rng);
        int v = (u + distDeslocamento(rng)) % n;
        mat[u][v] = 0;
        mat[v][u] = 0;
    }

    return mat;
}

// Gera uma seed única para a combinação (n, densidade, instancia)
unsigned int RandomGraph::seedParaInstancia(int n, double densidade, int instancia, unsigned int seedBase) {
    // Combina parâmetros com std::seed_seq para evitar colisões entre dimensões/instâncias
    std::uint32_t densidadeEscalado = static_cast<std::uint32_t>(std::llround(limitarDensidade(densidade) * 10000.0));
    std::seed_seq seq{
        static_cast<std::uint32_t>(seedBase),
        static_cast<std::uint32_t>(n),
        densidadeEscalado,
        static_cast<std::uint32_t>(instancia)
    };
    std::uint32_t resultado = 0;
    seq.generate(&resultado, &resultado + 1);
    return static_cast<unsigned int>(resultado);
}

// Verifica se o grafo é completo
bool RandomGraph::ehCompleto(const std::vector<std::vector<int>>& mat, int n) {
    if (n <= 1) {
        return true;
    }
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (mat[i][j] == 0) {
                return false;
            }
        }
    }
    return true;
}

// Calcula a densidade real do grafo: arestas / (n * (n - 1) / 2)
double RandomGraph::calcularDensidade(const std::vector<std::vector<int>>& mat, int n) {
    if (n < 2) {
        return 0.0;
    }
    long long arestas = 0;
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (mat[i][j] != 0) {
                ++arestas;
            }
        }
    }
    double maxArestas = static_cast<double>(n) * (n - 1) / 2.0;
    return static_cast<double>(arestas) / maxArestas;
}
