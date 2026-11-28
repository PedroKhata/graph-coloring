#pragma once

#include <vector>

class RandomGraph {
public:
    static std::vector<std::vector<int>> gerar(int n, double densidade = 0.5, unsigned int seed = 42);
    static unsigned int seedParaInstancia(int n, double densidade, int instancia, unsigned int seedBase = 42);
    static bool ehCompleto(const std::vector<std::vector<int>>& mat, int n);
    static double calcularDensidade(const std::vector<std::vector<int>>& mat, int n);
};
