#include "core/Validator.hpp"
#include <algorithm>
#include <iostream>

// Verifica se a coloração é completa e sem conflitos entre vértices adjacentes
bool Validator::validaColoracao(int n, const std::vector<std::vector<int>>& mat, const std::vector<int>& cor){
    // O vetor de cores precisa ter um elemento por vértice
    if(static_cast<int>(cor.size()) != n){
        std::cout << "Tamanho do vetor de cores (" << cor.size()
                  << ") diferente de n (" << n << ")\n";
        return false;
    }

    // Todo vértice precisa ter recebido uma cor
    for(int u = 0; u < n; ++u){
        if(cor[u] < 0){
            std::cout << "Vertice " << u << " ficou sem cor\n";
            return false;
        }
    }

    // Nenhum par de vértices adjacentes pode compartilhar a mesma cor
    for(int u = 0; u < n; ++u){
        for(int v = u + 1; v < n; ++v){
            if(mat[u][v] == 1 && cor[u] == cor[v]){
                std::cout << "Conflito encontrado entre o vertice " << u
                          << " e o vertice " << v
                          << " (ambos com a cor " << cor[u] << ")\n";
                return false;
            }
        }
    }
    return true; // Coloração completa
}

bool Validator::validaColoracao(int n, const std::vector<std::vector<int>>& mat, const Coloring& coloring){
    if(!validaColoracao(n, mat, coloring.cor)){
        return false;
    }

    // O num_cores informado precisa bater com as cores
    int esperado = coloring.cor.empty()
        ? 0
        : *std::max_element(coloring.cor.begin(), coloring.cor.end()) + 1;
    if(coloring.num_cores != esperado){
        std::cout << "num_cores informado (" << coloring.num_cores
                  << ") diferente do esperado (" << esperado << ")\n";
        return false;
    }
    return true;
}
