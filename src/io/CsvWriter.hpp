#pragma once

#include <fstream>
#include <string>
#include <vector>
#include "benchmark/Benchmark.hpp"

class CsvWriter {
public:
    // Abre o arquivo CSV
    explicit CsvWriter(const std::string& caminho, bool escreverCabecalho = true);
    ~CsvWriter();

    CsvWriter(const CsvWriter&) = delete;
    CsvWriter& operator=(const CsvWriter&) = delete;

    // Indica se o arquivo foi aberto com sucesso
    bool aberto() const;

    // Grava uma linha de resultado
    bool escrever(const BenchmarkResult& resultado);

    // Fecha o arquivo
    void fechar();

    // Atalho para gravar todos os resultados de uma só vez
    static bool escreverResultados(const std::string& caminho,
                                   const std::vector<BenchmarkResult>& resultados);

    // Gravar um CSV resumo com as médias por dimensão
    static bool escreverResumo(const std::string& caminho,
                               const std::vector<BenchmarkSummary>& resumos);

private:
    std::ofstream arquivo_;
};
