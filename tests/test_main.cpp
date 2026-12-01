#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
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

namespace {

using Matriz = std::vector<std::vector<int>>;
using Arestas = std::vector<std::pair<int, int>>;

int g_verificacoes = 0;
int g_falhas = 0;

#define CHECK_MSG(cond, msg)                                                      \
    do {                                                                          \
        ++g_verificacoes;                                                         \
        if (!(cond)) {                                                            \
            ++g_falhas;                                                           \
            std::ostringstream _oss;                                              \
            _oss << msg;                                                          \
            std::cerr << "  [FALHOU] " << __FILE__ << ":" << __LINE__             \
                      << "  " << #cond << "  " << _oss.str() << "\n";             \
        }                                                                         \
    } while (0)

#define CHECK(cond) CHECK_MSG(cond, "")

// Silencia std::cout enquanto existir (o Validator imprime ao detectar erro)
class SilenciarCout {
public:
    SilenciarCout() : original_(std::cout.rdbuf(buffer_.rdbuf())) {}
    ~SilenciarCout() { std::cout.rdbuf(original_); }
    SilenciarCout(const SilenciarCout&) = delete;
    SilenciarCout& operator=(const SilenciarCout&) = delete;

private:
    std::streambuf* original_;
    std::ostringstream buffer_;
};

// Remove o arquivo temporário ao sair do escopo
struct ArquivoTemporario {
    std::filesystem::path caminho;
    explicit ArquivoTemporario(const std::string& nome)
        : caminho(std::filesystem::temp_directory_path() / nome) {}
    ~ArquivoTemporario() {
        std::error_code ec;
        std::filesystem::remove(caminho, ec);
    }
    std::string str() const { return caminho.string(); }
};

void executar(const std::string& nome, void (*teste)()) {
    std::cout << "[Teste] " << nome << "...\n";
    const int falhasAntes = g_falhas;
    teste();
    std::cout << (g_falhas == falhasAntes ? "  OK\n" : "  FALHOU\n");
}

// Cria uma matriz de adjacência n x n (não direcionado, sem laços)
Matriz criarGrafo(int n, const Arestas& arestas) {
    Matriz mat(n, std::vector<int>(n, 0));
    for (const auto& [u, v] : arestas) {
        mat[u][v] = 1;
        mat[v][u] = 1;
    }
    return mat;
}

// Verifica o tamanho do vetor e se as cores estão em [0, num_cores - 1]
void verificarIntervaloCores(const Coloring& resultado, int n) {
    CHECK_MSG(static_cast<int>(resultado.cor.size()) == n,
              "tamanho=" << resultado.cor.size() << " n=" << n);
    for (int cor : resultado.cor) {
        CHECK_MSG(cor >= 0 && cor < resultado.num_cores,
                  "cor=" << cor << " num_cores=" << resultado.num_cores);
    }
}

// Mesma ordem usada em todos os testes: Greedy, Welsh-Powell, DSATUR
const std::vector<std::pair<std::string, HeuristicFn>>& heuristicas() {
    static const std::vector<std::pair<std::string, HeuristicFn>> lista = {
        {"Greedy", greedy},
        {"WelshPowell", welshPowell},
        {"DSATUR", dsatur}
    };
    return lista;
}

std::vector<std::string> lerLinhas(const std::filesystem::path& caminho) {
    std::ifstream in(caminho);
    CHECK_MSG(in.is_open(), "nao abriu " << caminho);
    std::vector<std::string> linhas;
    std::string linha;
    while (std::getline(in, linha)) {
        linhas.push_back(linha);
    }
    return linhas;
}

void testarValidator() {
    const Matriz k3 = criarGrafo(3, {{0, 1}, {1, 2}, {0, 2}});

    // Coloração válida de K3
    CHECK(Validator::validaColoracao(3, k3, Coloring{{0, 1, 2}, 3}));

    // As verificações abaixo devem falhar; o Validator imprime o motivo
    SilenciarCout silencio;

    // Dois vértices adjacentes com a mesma cor
    CHECK(!Validator::validaColoracao(3, k3, Coloring{{0, 0, 1}, 2}));

    // Vértice sem cor e sem nenhum conflito entre vizinhos
    const Matriz vazio3 = criarGrafo(3, {});
    CHECK(!Validator::validaColoracao(3, vazio3, Coloring{{0, -1, 0}, 1}));

    // Vetor de cores com tamanho diferente de n
    CHECK(!Validator::validaColoracao(3, k3, Coloring{{0, 1}, 2}));

    // Coloração correta, mas num_cores inconsistente com o vetor
    CHECK(!Validator::validaColoracao(3, k3, Coloring{{0, 1, 2}, 2}));
}

struct CasoConhecido {
    std::string descricao;
    int n;
    Arestas arestas;
    // Cores esperadas na ordem {Greedy, WelshPowell, DSATUR}.
    // -1 = só valida a coloração, sem fixar o número de cores.
    std::array<int, 3> esperado;
};

void testarCasosConhecidos() {
    const std::vector<CasoConhecido> casos = {
        {"Triangulo K3 (numero cromatico = 3)", 3,
         {{0, 1}, {1, 2}, {0, 2}}, {3, 3, 3}},

        {"Ciclo par C4 (numero cromatico = 2)", 4,
         {{0, 1}, {1, 2}, {2, 3}, {3, 0}}, {2, 2, 2}},

        {"Ciclo impar C5 (numero cromatico = 3)", 5,
         {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 0}}, {3, 3, 3}},

        // Ordem natural 0, 1, 2, 3 faz o Greedy usar 3 cores; Welsh-Powell ordena por grau e usa 2
        {"Caminho P4 (0-2-3-1): Greedy = 3, Welsh-Powell = 2", 4,
         {{0, 2}, {2, 3}, {3, 1}}, {3, 2, 2}},

        {"Grafo desconexo com vertices isolados (n = 4, aresta 0-1)", 4,
         {{0, 1}}, {2, 2, 2}},

        {"Grafo sem arestas (n = 4)", 4, {}, {1, 1, 1}},

        {"Grafo vazio (n = 0)", 0, {}, {0, 0, 0}},

        // Grafo do slide do DSATUR (vertices 1..8 do slide = 0..7 aqui).
        // O numero cromatico e 3, mas as tres heuristicas usam 4 cores
        {"Exemplo do slide DSATUR (otimo = 3, heuristicas = 4)", 8,
         {{0, 1}, {0, 2}, {0, 3}, {0, 4}, {1, 2}, {1, 3}, {1, 5},
          {4, 6}, {4, 7}, {5, 6}, {5, 7}, {6, 7}}, {4, 4, 4}},

        // Grafo coroa (bipartido, numero cromatico = 2): a ordem natural faz o
        // Greedy usar 3 cores, enquanto o DSATUR acha o otimo.
        // O Welsh-Powell depende do desempate do Quicksort, entao nao fixamos.
        {"Grafo coroa (bipartido): Greedy = 3, DSATUR = 2", 6,
         {{0, 3}, {0, 5}, {2, 1}, {2, 5}, {4, 1}, {4, 3}}, {3, -1, 2}},
    };

    const auto& lista = heuristicas();

    for (const auto& caso : casos) {
        std::cout << "  - " << caso.descricao << "\n";
        Matriz mat = criarGrafo(caso.n, caso.arestas);

        for (size_t h = 0; h < lista.size(); ++h) {
            const auto& [nome, fn] = lista[h];
            Coloring res = fn(mat, caso.n);

            verificarIntervaloCores(res, caso.n);
            CHECK_MSG(Validator::validaColoracao(caso.n, mat, res),
                      nome << " gerou coloracao invalida");
            if (caso.esperado[h] >= 0) {
                CHECK_MSG(res.num_cores == caso.esperado[h],
                          nome << ": obtido=" << res.num_cores
                               << " esperado=" << caso.esperado[h]);
            }
        }
    }
}

void testarPropriedades() {
    const auto& lista = heuristicas();

    for (int n : {10, 30, 60}) {
        for (double d : {0.1, 0.5, 0.9}) {
            for (int inst = 1; inst <= 5; ++inst) {
                Matriz mat = RandomGraph::gerar(n, d, RandomGraph::seedParaInstancia(n, d, inst));
                const Matriz original = mat;

                int grauMax = 0;
                for (int i = 0; i < n; ++i) {
                    int grau = 0;
                    for (int j = 0; j < n; ++j) grau += mat[i][j];
                    grauMax = std::max(grauMax, grau);
                }

                for (const auto& [nome, fn] : lista) {
                    Coloring res = fn(mat, n);
                    verificarIntervaloCores(res, n);
                    CHECK_MSG(Validator::validaColoracao(n, mat, res),
                              nome << " invalida (n=" << n << ", d=" << d << ", inst=" << inst << ")");
                    // Limite classico: qualquer heuristica sequencial usa no maximo grau_max + 1 cores
                    CHECK_MSG(res.num_cores <= grauMax + 1,
                              nome << ": " << res.num_cores << " cores > grauMax+1=" << grauMax + 1);
                    // O benchmark roda as tres no MESMO grafo: ninguem pode altera-lo
                    CHECK_MSG(mat == original, nome << " alterou a matriz de adjacencia");
                }
            }
        }
    }
}

void testarBenchmark() {
    Matriz p4 = criarGrafo(4, {{0, 2}, {2, 3}, {3, 1}});

    BenchmarkResult r1 = Benchmark::medirTempo("Greedy", greedy, p4, 4, 0.5, 1, false);
    CHECK(r1.valida);
    CHECK(r1.num_cores == 3);
    CHECK(r1.tempo_ms >= 0.0);
    CHECK(r1.heuristica == "Greedy");
    CHECK(r1.n == 4 && r1.instancia == 1);

    BenchmarkResult r2 = Benchmark::medirTempo("WelshPowell", welshPowell, p4, 4, 0.5, 1, false);
    CHECK(r2.valida);
    CHECK(r2.num_cores == 2);
    CHECK(r2.tempo_ms >= 0.0);
    CHECK(r2.heuristica == "WelshPowell");

    BenchmarkSummary media = Benchmark::calcularMedia({
        {4, 0.5, 1, "WelshPowell", 2, 1.0, true},
        {4, 0.5, 2, "WelshPowell", 4, 3.0, true}
    });
    CHECK(media.n == 4);
    CHECK(media.heuristica == "WelshPowell");
    CHECK(media.media_cores == 3.0);
    CHECK(media.media_tempo_ms == 2.0);

    // Lote vazio nao pode quebrar
    BenchmarkSummary vazio = Benchmark::calcularMedia({});
    CHECK(vazio.n == 0 && vazio.media_cores == 0.0 && vazio.media_tempo_ms == 0.0);
}

void testarRandomGraph() {
    const unsigned int seedA = RandomGraph::seedParaInstancia(20, 0.5, 1);
    const unsigned int seedB = RandomGraph::seedParaInstancia(20, 0.5, 2);
    const Matriz g1 = RandomGraph::gerar(20, 0.5, seedA);
    const Matriz g1Copia = RandomGraph::gerar(20, 0.5, seedA);
    const Matriz g2 = RandomGraph::gerar(20, 0.5, seedB);

    CHECK(g1 == g1Copia);                       // mesma seed, mesmo grafo
    CHECK(g1 != g2);                            // instancias diferentes
    CHECK(RandomGraph::gerar(0, 0.5, seedA).empty());

    // Simetria, diagonal nula e valores 0/1
    for (int i = 0; i < 20; ++i) {
        CHECK(g1[i][i] == 0);
        for (int j = i + 1; j < 20; ++j) {
            CHECK(g1[i][j] == g1[j][i]);
            CHECK(g1[i][j] == 0 || g1[i][j] == 1);
        }
    }

    // Mesmo com densidade 1.0, grafos com n >= 2 nunca devem ser completos
    for (int tam : {2, 3, 10}) {
        Matriz quaseCompleto = RandomGraph::gerar(tam, 1.0, 42);
        CHECK_MSG(!RandomGraph::ehCompleto(quaseCompleto, tam), "n=" << tam);
    }

    // Densidade real próxima da pedida
    Matriz grande = RandomGraph::gerar(200, 0.5, RandomGraph::seedParaInstancia(200, 0.5, 1));
    const double dReal = RandomGraph::calcularDensidade(grande, 200);
    CHECK_MSG(dReal > 0.45 && dReal < 0.55, "densidade real=" << dReal);
}

void testarCsvWriter() {
    ArquivoTemporario stream("gc_test_stream.csv");
    ArquivoTemporario lote("gc_test_lote.csv");
    ArquivoTemporario resumo("gc_test_resumo.csv");
    ArquivoTemporario escape("gc_test_escape.csv");

    // Valores fixos (sem depender do relogio) para comparar o texto gerado
    const BenchmarkResult r1{4, 0.5, 1, "Greedy", 3, 0.123456, true};
    const BenchmarkResult r2{4, 0.5, 2, "WelshPowell", 2, 12.5, true};

    {
        CsvWriter writer(stream.str());
        CHECK(writer.aberto());
        CHECK(writer.escrever(r1));
        CHECK(writer.escrever(r2));
    }
    const auto linhasStream = lerLinhas(stream.caminho);
    CHECK(linhasStream.size() == 3);
    if (linhasStream.size() == 3) {
        CHECK(linhasStream[0] == "n,densidade,instancia,heuristica,num_cores,tempo_ms");
        CHECK(linhasStream[1] == "4,0.5,1,Greedy,3,0.123456");
        CHECK(linhasStream[2] == "4,0.5,2,WelshPowell,2,12.500000");
    }

    // O metodo em lote precisa gerar exatamente o mesmo arquivo
    CHECK(CsvWriter::escreverResultados(lote.str(), {r1, r2}));
    CHECK(lerLinhas(lote.caminho) == linhasStream);

    // Resumo com medias
    const BenchmarkSummary media{4, 0.5, "WelshPowell", 3.0, 2.0};
    CHECK(CsvWriter::escreverResumo(resumo.str(), {media}));
    const auto linhasResumo = lerLinhas(resumo.caminho);
    CHECK(linhasResumo.size() == 2);
    if (linhasResumo.size() == 2) {
        CHECK(linhasResumo[0] == "n,densidade,heuristica,media_cores,media_tempo_ms");
        CHECK(linhasResumo[1] == "4,0.5,WelshPowell,3.00,2.000000");
    }

    // Nome com virgula precisa ser escapado com aspas
    const BenchmarkResult rEscape{4, 0.5, 1, "A,B", 3, 1.0, true};
    CHECK(CsvWriter::escreverResultados(escape.str(), {rEscape}));
    const auto linhasEscape = lerLinhas(escape.caminho);
    CHECK(linhasEscape.size() == 2);
    if (linhasEscape.size() == 2) {
        CHECK(linhasEscape[1] == "4,0.5,1,\"A,B\",3,1.000000");
    }
}

}  // namespace

int main() {
    executar("Validator", testarValidator);
    executar("Heuristicas em grafos conhecidos", testarCasosConhecidos);
    executar("Propriedades em grafos aleatorios", testarPropriedades);
    executar("Benchmark (medirTempo e calcularMedia)", testarBenchmark);
    executar("RandomGraph", testarRandomGraph);
    executar("CsvWriter", testarCsvWriter);

    std::cout << "\n" << g_verificacoes << " verificacoes, " << g_falhas << " falha(s).\n";
    if (g_falhas == 0) {
        std::cout << "Todos os testes passaram com sucesso!\n";
        return 0;
    }
    std::cout << "Ha testes falhando.\n";
    return 1;
}