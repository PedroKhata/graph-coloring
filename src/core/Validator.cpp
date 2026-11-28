#include "core/Validator.hpp"
#include <iostream>

// Verifica se há algum par de vértices adjacentes com a mesma cor
bool Validator::validaColoracao(int n, const std::vector<std::vector<int>>& mat, const std::vector<int>& cor){
    for(int u = 0; u < n; ++u){
        for(int v = 0; v < n; ++v){
            // Se existe aresta entre u e v (e não é o mesmo vértice)
            if(mat[u][v] == 1 && u != v){
                if(cor[u] == cor[v]){
                    std::cout << "Conflito encontrado entre o vertice " << u
                              << " e o vertice " << v
                              << " (ambos com a cor " << cor[u] << ")\n";
                    return false;
                }
            }
        }
    }
    return true; // Nenhum conflito encontrado
}

bool Validator::validaColoracao(int n, const std::vector<std::vector<int>>& mat, const Coloring& coloring){
    return validaColoracao(n, mat, coloring.cor);
}
