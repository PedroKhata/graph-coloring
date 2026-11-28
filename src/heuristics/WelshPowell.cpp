#include "heuristics/WelshPowell.hpp"

#include <algorithm>

// Troca dois pares (grau, id_vertice) de posição
void trocar(std::pair<int,int>& a, std::pair<int,int>& b){
    std::pair<int,int> temp = a;
    a = b;
    b = temp;
}

// Calcula o grau (número de vizinhos) de cada vértice na matriz de adjacência
void calcularGrau(std::vector<std::vector<int>>& mat, int n, std::vector<int>& graus){
    for(int i = 0; i < n; i++){
        int grau = 0;
        for(int j = 0; j < n; j++){
            if(mat[i][j] == 1){
                grau++;
            }
        }
        graus.push_back(grau);
    }
}

// Particiona o vetor para o Quicksort em ordem DECRESCENTE (maior grau primeiro)
int particionar(std::vector<std::pair<int,int>>& arr, int baixo, int alto){
    int pivo = arr[alto].first; // Escolhe o grau do último elemento como pivô
    int i = (baixo - 1);

    for(int j = baixo; j <= alto - 1; j++){
        // >= garante ordem decrescente (maiores graus ficam à esquerda)
        if(arr[j].first >= pivo){
            i++;
            trocar(arr[i], arr[j]);
        }
    }
    trocar(arr[i + 1], arr[alto]);
    return (i + 1);
}

// Ordena recursivamente os pares (grau, id_vertice) usando Quicksort
void quickSort(std::vector<std::pair<int,int>>& arr, int baixo, int alto){
    if(baixo < alto){
        int pi = particionar(arr, baixo, alto);
        quickSort(arr, baixo, pi - 1);
        quickSort(arr, pi + 1, alto);
    }
}

// Executa a heurística de Welsh-Powell para coloração de grafos
Coloring welshPowell(std::vector<std::vector<int>>& mat, int n){
    // 1. Calcula o grau de cada vértice
    std::vector<int> graus;
    calcularGrau(mat, n, graus);

    // 2. Associa cada grau ao ID original do vértice: {grau, vertice}
    std::vector<std::pair<int, int>> grau_vertice(n);
    for (int i = 0; i < n; ++i) {
        grau_vertice[i] = {graus[i], i};
    }

    // 3. Ordena do maior para o menor grau mantendo o ID do vértice junto
    quickSort(grau_vertice, 0, n - 1);

    // 4. Extrai apenas a sequência de IDs de vértices na ordem decrescente de grau
    std::vector<int> verticesOrdenados(n);
    for (int i = 0; i < n; ++i) {
        verticesOrdenados[i] = grau_vertice[i].second;
    }

    // 5. Inicializa o vetor de cores com -1 (indica que nenhum vértice foi colorido ainda)
    std::vector<int> cores(n, -1);
    int cor_atual = 0;
    bool podeColorir;
    int verticesColoridos = 0;

    // 6. Loop externo: cria novas cores até que todos os vértices sejam pintados
    while(verticesColoridos < n){
        // Percorre os vértices na ordem de maior para menor grau
        for(int v : verticesOrdenados){
            if(cores[v] == -1){ // Só tenta colorir se ainda não tiver cor
                podeColorir = true;

                // Verifica se algum vizinho 'u' de 'v' já usa 'cor_atual'
                for(int u = 0; u < n; ++u){
                    if(cores[u] == cor_atual && mat[v][u] == 1){
                        podeColorir = false;
                        break; // Conflito encontrado: não pode usar 'cor_atual' em 'v'
                    }
                }

                // Se nenhum vizinho tem 'cor_atual', pinta 'v' com ela
                if(podeColorir){
                    cores[v] = cor_atual;
                    verticesColoridos++;
                }
            }
        }
        cor_atual++; // Passa para a próxima cor após varrer a lista
    }

    // Monta o resultado no struct
    int num_cores = cores.empty() ? 0 : *std::max_element(cores.begin(), cores.end()) + 1;
    return Coloring{cores, num_cores};
}
