#pragma once

#include <vector>
#include "core/Coloring.hpp"

class Validator {
public:
    // Verifica se há algum par de vértices adjacentes com a mesma cor
    static bool validaColoracao(int n, const std::vector<std::vector<int>>& mat, const std::vector<int>& cor);

    // Validar diretamente Coloring
    static bool validaColoracao(int n, const std::vector<std::vector<int>>& mat, const Coloring& coloring);
};
