#pragma once

#include <vector>
#include "core/Coloring.hpp"

// Executa a heurística DSATUR (Brélaz, 1979)
// Recebe a matriz de adjacência e o número de vértices.
// Retorna um Coloring com o vetor de cores e o número de cores utilizadas
Coloring dsatur(const std::vector<std::vector<int>>& mat, int n);
