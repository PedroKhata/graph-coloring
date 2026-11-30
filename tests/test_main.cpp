#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "benchmark/Benchmark.hpp"
#include "core/Coloring.hpp"
#include "core/Validator.hpp"
#include "generator/RandomGraph.hpp"
#include "heuristics/Dsatur.hpp"
#include "heuristics/Greedy.hpp"
#include "heuristics/WelshPowell.hpp"
#include "io/CsvWriter.hpp"

// Cria uma matriz de adjacência n x n (grafo não direcionado, sem laços)
std::vector<std::vector<int>> criarGrafo(int n, const std::vector<std::pair<int, int>>& arestas) {
    std::vector<std::vector<int>> mat(n, std::vector<int>(n, 0));
    for (const auto& [u, v] : arestas) {
        mat[u][v] = 1;
        mat[v][u] = 1;
    }
    return mat;
}

// Verifica se todas as cores atribuídas estão dentro do intervalo [0, num_cores - 1]
void verificarIntervaloCores(const Coloring& resultado, int n) {
    assert(static_cast<int>(resultado.cor.size()) == n);
    for (int cor : resultado.cor) {
        assert(cor >= 0 && cor < resultado.num_cores);
    }
}

void testarValidator() {
    std::cout << "[Teste] Validator...\n";

    // Triângulo K3: coloração válida {0, 1, 2}
    auto k3 = criarGrafo(3, {{0, 1}, {1, 2}, {0, 2}});
    Coloring valida{{0, 1, 2}, 3};
    assert(Validator::validaColoracao(3, k3, valida) == true);

    // Triângulo K3: coloração inválida {0, 0, 1} (vértices 0 e 1 adjacentes com mesma cor)
    std::cout << "  (Conflito esperado abaixo para validar deteccao de erro)\n  ";
    Coloring invalida{{0, 0, 1}, 2};
    assert(Validator::validaColoracao(3, k3, invalida) == false);

    std::cout << "  OK\n";
}

// Executa Gulosa, WelshPowell e DSATUR em um grafo conhecido e valida resultado e número de cores
void testarCaso(const std::string& descricao,
                int n,
                const std::vector<std::pair<int, int>>& arestas,
                int coresEsperadasGreedy,
                int coresEsperadasWP) {
    std::cout << "[Teste] " << descricao << "...\n";
    auto mat = criarGrafo(n, arestas);

    Coloring resGreedy = greedy(mat, n);
    verificarIntervaloCores(resGreedy, n);
    assert(Validator::validaColoracao(n, mat, resGreedy));
    assert(resGreedy.num_cores == coresEsperadasGreedy);

    Coloring resWP = welshPowell(mat, n);
    verificarIntervaloCores(resWP, n);
    assert(Validator::validaColoracao(n, mat, resWP));
    assert(resWP.num_cores == coresEsperadasWP);

    // Em todos os casos testados aqui, o DSATUR usa o mesmo numero de cores do Welsh-Powell
    Coloring resDsatur = dsatur(mat, n);
    verificarIntervaloCores(resDsatur, n);
    assert(Validator::validaColoracao(n, mat, resDsatur));
    assert(resDsatur.num_cores == coresEsperadasWP);

    std::cout << "  OK\n";
}

int main() {
    testarValidator();

    testarCaso("Triangulo K3 (numero cromatico = 3)", 3,
               {{0, 1}, {1, 2}, {0, 2}}, 3, 3);

    testarCaso("Ciclo par C4 (numero cromatico = 2)", 4,
               {{0, 1}, {1, 2}, {2, 3}, {3, 0}}, 2, 2);

    testarCaso("Ciclo impar C5 (numero cromatico = 3)", 5,
               {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 0}}, 3, 3);

    // Ordem natural 0, 1, 2, 3 faz o Greedy usar 3 cores; Welsh-Powell ordena por grau e usa 2
    testarCaso("Caminho P4 (0-2-3-1): Greedy = 3 vs Welsh-Powell = 2", 4,
               {{0, 2}, {2, 3}, {3, 1}}, 3, 2);

    testarCaso("Grafo desconexo com vertices isolados (n = 4, aresta 0-1)", 4,
               {{0, 1}}, 2, 2);

    testarCaso("Grafo sem arestas (n = 4)", 4, {}, 1, 1);

    testarCaso("Grafo vazio (n = 0)", 0, {}, 0, 0);

    // Grafo de exemplo do slide DSATUR (vertices 1..8 do slide = 0..7 aqui).
    // O numero cromatico e 3, mas as tres heuristicas usam 4 cores
    testarCaso("Exemplo do slide DSATUR (otimo = 3, heuristicas = 4)", 8,
               {{0, 1}, {0, 2}, {0, 3}, {0, 4}, {1, 2}, {1, 3}, {1, 5},
                {4, 6}, {4, 7}, {5, 6}, {5, 7}, {6, 7}}, 4, 4);

    // Verifica Benchmark::medirTempo e Benchmark::calcularMedia
    std::cout << "[Teste] Benchmark (medirTempo e calcularMedia)...\n";
    auto p4 = criarGrafo(4, {{0, 2}, {2, 3}, {3, 1}});
    BenchmarkResult r1 = Benchmark::medirTempo("Greedy", greedy, p4, 4, 0.5, 1, true);
    BenchmarkResult r2 = Benchmark::medirTempo("WelshPowell", welshPowell, p4, 4, 0.5, 1, true);
    assert(r1.valida && r1.num_cores == 3 && r1.tempo_ms >= 0.0 && r1.heuristica == "Greedy");
    assert(r2.valida && r2.num_cores == 2 && r2.tempo_ms >= 0.0 && r2.heuristica == "WelshPowell");

    BenchmarkSummary media = Benchmark::calcularMedia({
        {4, 0.5, 1, "WelshPowell", 2, 1.0, true},
        {4, 0.5, 2, "WelshPowell", 4, 3.0, true}
    });
    std::cout << "Media calculada (" << media.heuristica << ", n=" << media.n << "): "
              << media.media_cores << " cores, " << media.media_tempo_ms << " ms\n";
    assert(media.n == 4 && media.heuristica == "WelshPowell");
    assert(media.media_cores == 3.0 && media.media_tempo_ms == 2.0);
    std::cout << "  OK\n";

    // Verifica RandomGraph (simetria, seed fixa, nao completude, integracao)
    std::cout << "[Teste] RandomGraph...\n";
    unsigned int seedA = RandomGraph::seedParaInstancia(20, 0.5, 1);
    unsigned int seedB = RandomGraph::seedParaInstancia(20, 0.5, 2);
    auto g1 = RandomGraph::gerar(20, 0.5, seedA);
    auto g1Copia = RandomGraph::gerar(20, 0.5, seedA);
    auto g2 = RandomGraph::gerar(20, 0.5, seedB);
    assert(g1 == g1Copia);
    assert(g1 != g2);
    assert(RandomGraph::gerar(0, 0.5, seedA).empty());

    for (int i = 0; i < 20; ++i) {
        assert(g1[i][i] == 0);
        for (int j = i + 1; j < 20; ++j) {
            assert(g1[i][j] == g1[j][i]);
            assert(g1[i][j] == 0 || g1[i][j] == 1);
        }
    }

    // Mesmo com densidade 1.0, grafos com n >= 2 nunca devem ser completos
    for (int tam : {2, 3, 10}) {
        auto quaseCompleto = RandomGraph::gerar(tam, 1.0, 42);
        assert(!RandomGraph::ehCompleto(quaseCompleto, tam));
    }

    // Coloração valida sobre grafo gerado aleatoriamente
    assert(Validator::validaColoracao(20, g1, greedy(g1, 20)));
    assert(Validator::validaColoracao(20, g1, welshPowell(g1, 20)));
    assert(Validator::validaColoracao(20, g1, dsatur(g1, 20)));
    std::cout << "  OK\n";

    // Verifica CsvWriter (RAII streaming + metodos estaticos)
    std::cout << "[Teste] CsvWriter...\n";
    auto dirTemp = std::filesystem::temp_directory_path();
    auto caminhoStream = dirTemp / "gc_test_stream.csv";
    auto caminhoLote = dirTemp / "gc_test_lote.csv";
    auto caminhoResumo = dirTemp / "gc_test_resumo.csv";

    auto lerLinhas = [](const std::filesystem::path& caminho) {
        std::ifstream in(caminho);
        assert(in.is_open());
        std::vector<std::string> linhas;
        std::string linha;
        while (std::getline(in, linha)) {
            linhas.push_back(linha);
        }
        return linhas;
    };

    {
        CsvWriter writer(caminhoStream.string());
        assert(writer.aberto());
        assert(writer.escrever(r1));
        assert(writer.escrever(r2));
    }
    auto linhasStream = lerLinhas(caminhoStream);
    assert(linhasStream.size() == 3);
    assert(linhasStream[0] == "n,densidade,instancia,heuristica,num_cores,tempo_ms");

    assert(CsvWriter::escreverResultados(caminhoLote.string(), {r1, r2}));
    assert(lerLinhas(caminhoLote) == linhasStream);

    assert(CsvWriter::escreverResumo(caminhoResumo.string(), {media}));
    auto linhasResumo = lerLinhas(caminhoResumo);
    assert(linhasResumo.size() == 2);
    assert(linhasResumo[0] == "n,densidade,heuristica,media_cores,media_tempo_ms");
    assert(linhasResumo[1] == "4,0.5,WelshPowell,3.00,2.000");

    std::error_code ec;
    std::filesystem::remove(caminhoStream, ec);
    std::filesystem::remove(caminhoLote, ec);
    std::filesystem::remove(caminhoResumo, ec);
    std::cout << "  OK\n";

    std::cout << "\nTodos os testes passaram com sucesso!\n";
    return 0;
}
