#include "heuristics/Greedy.hpp"
#include <utility>
#include <algorithm>
#include <set>
#include <vector>

void criarListaVizinhos(std::vector<std::vector<int>>& mat, int n, std::vector<std::vector<int>>& vizinhos) {
    for (int u = 0; u < n; ++u) {
        for (int v = 0; v < n; ++v) {
            if (mat[u][v] != 0) {
                vizinhos[u].push_back(v);
            }
        }
    }
}

Coloring greedy(std::vector<std::vector<int>>& mat, int n) {
    std::vector<int> usada(n, 0);
    std::vector<std::vector<int>> vizinhos(n);
    criarListaVizinhos(mat,n,vizinhos);
    std::vector<int> cores(n, -1);

    for (int u = 0; u < n; ++u) {
        // 1. Marca as cores dos vizinhos já coloridos
        for (int vizinho : vizinhos[u]) {
            if (cores[vizinho] != -1) {
                usada[cores[vizinho]] = 1;
            }
        }
        // 2. Pega a menor cor disponível
        int cor = 0;
        while (usada[cor]) {
            ++cor;
        }
        cores[u] = cor;

        // 3. Reseta
        for (int vizinho : vizinhos[u]) {
            if (cores[vizinho] != -1) {
                usada[cores[vizinho]] = 0;
            }
        }
    }
    int num_cores = cores.empty() ? 0 : *std::max_element(cores.begin(), cores.end()) + 1;
    return Coloring{cores, num_cores};
}