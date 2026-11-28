#pragma once

#include <vector>
#include <utility>
#include "core/Coloring.hpp"

// Troca dois pares (grau, id_vertice) de posição
void trocar(std::pair<int,int>& a, std::pair<int,int>& b);

// Calcula o grau (número de vizinhos) de cada vértice na matriz de adjacência
void calcularGrau(std::vector<std::vector<int>>& mat, int n, std::vector<int>& graus);

// Particiona o vetor para o Quicksort em ordem DECRESCENTE (maior grau primeiro)
int particionar(std::vector<std::pair<int,int>>& arr, int baixo, int alto);

// Ordena recursivamente os pares (grau, id_vertice) usando Quicksort
void quickSort(std::vector<std::pair<int,int>>& arr, int baixo, int alto);

// Executa a heurística de Welsh-Powell
// Recebe a matriz de adjacência e o número de vértices.
// Retorna um Coloring com o vetor de cores e o número cromático encontrado
Coloring welshPowell(std::vector<std::vector<int>>& mat, int n);
