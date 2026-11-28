#pragma once

#include <vector>

// Todas as heurísticas (Greedy, WelshPowell, Dsatur) devem retornar este struct.
struct Coloring {
    std::vector<int> cor;
    int num_cores;
};
