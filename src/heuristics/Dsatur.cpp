#include "heuristics/Dsatur.hpp"

#include <algorithm>
#include <numeric>

// Executa a heurística DSATUR para coloração de grafos
Coloring dsatur(const std::vector<std::vector<int>>& mat, int n){
    // 1. Calcula o grau de cada vértice
    std::vector<int> graus(n, 0);
    for(int i = 0; i < n; ++i){
        for(int j = 0; j < n; ++j){
            if(mat[i][j] == 1){
                graus[i]++;
            }
        }
    }

    // 2. Ordena os vértices em ordem decrescente de grau
    // stable_sort mantém a ordem dos índices quando os graus são iguais
    std::vector<int> ordem(n);
    std::iota(ordem.begin(), ordem.end(), 0); // 0, 1, ..., n-1
    std::stable_sort(ordem.begin(), ordem.end(),
                     [&graus](int a, int b){ return graus[a] > graus[b]; });

    // 3. Inicializa as estruturas auxiliares
    std::vector<int> cores(n, -1);            // -1 indica vértice sem cor
    std::vector<int> saturacao(n, 0);         // nº de cores diferentes entre os vizinhos
    std::vector<int> grauNaoColorido = graus; // grau no subgrafo ainda não colorido

    // corVizinha[v][c] == 1 indica que v tem algum vizinho com a cor c
    std::vector<std::vector<char>> corVizinha(n, std::vector<char>(n, 0));

    // 4. A cada iteração, escolhe e colore um vértice
    for(int coloridos = 0; coloridos < n; ++coloridos){
        // 4.1 Seleciona o vértice de maior saturação.
        // Empate: maior grau no subgrafo não colorido.
        // Persistindo o empate: o primeiro na lista ordenada.
        // Na 1ª iteração todas as saturações são 0 e os graus não mudaram,
        // então o escolhido é um vértice de grau máximo.
        int escolhido = -1;
        for(int v : ordem){
            if(cores[v] != -1){
                continue; // já colorido
            }
            if(escolhido == -1 ||
               saturacao[v] > saturacao[escolhido] ||
               (saturacao[v] == saturacao[escolhido] &&
                grauNaoColorido[v] > grauNaoColorido[escolhido])){
                escolhido = v;
            }
        }

        // 4.2 Atribui a cor de menor índice disponível
        // O índice não passa de n-1: antes desta iteração há no máximo n-1
        // vértices coloridos, então no máximo n-1 cores estão bloqueadas
        int cor = 0;
        while(corVizinha[escolhido][cor]){
            ++cor;
        }
        cores[escolhido] = cor;

        // 4.3 Atualiza a saturação e o grau dos vizinhos ainda não coloridos
        for(int u = 0; u < n; ++u){
            if(mat[escolhido][u] == 1 && cores[u] == -1){
                grauNaoColorido[u]--;
                if(!corVizinha[u][cor]){
                    corVizinha[u][cor] = 1;
                    saturacao[u]++;
                }
            }
        }
    }

    // Monta o resultado no struct
    int num_cores = cores.empty() ? 0 : *std::max_element(cores.begin(), cores.end()) + 1;
    return Coloring{cores, num_cores};
}
