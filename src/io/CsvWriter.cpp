#include "io/CsvWriter.hpp"

#include <filesystem>
#include <iomanip>
#include <locale>

namespace {
// Garante que o diretório exista
bool abrirArquivoCsv(std::ofstream& stream, const std::string& caminho) {
    std::filesystem::path destino(caminho);
    if (destino.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(destino.parent_path(), ec);
        if (ec) {
            return false;
        }
    }

    stream.open(caminho, std::ios::out | std::ios::trunc);
    if (!stream.is_open()) {
        return false;
    }

    stream.imbue(std::locale::classic());
    return true;
}

std::string escaparCsv(const std::string& texto) {
    if (texto.find_first_of(",\"\n\r") == std::string::npos) {
        return texto;
    }
    std::string saida = "\"";
    for (char c : texto) {
        if (c == '"') {
            saida += "\"\"";
        } else {
            saida += c;
        }
    }
    saida += '"';
    return saida;
}
} // namespace

CsvWriter::CsvWriter(const std::string& caminho, bool escreverCabecalho) {
    if (abrirArquivoCsv(arquivo_, caminho) && escreverCabecalho) {
        arquivo_ << "n,densidade,instancia,heuristica,num_cores,tempo_ms\n";
        arquivo_.flush();
    }
}

CsvWriter::~CsvWriter() {
    fechar();
}

bool CsvWriter::aberto() const {
    return arquivo_.is_open();
}

bool CsvWriter::escrever(const BenchmarkResult& resultado) {
    if (!arquivo_.is_open()) {
        return false;
    }

    arquivo_ << resultado.n << ','
             << std::defaultfloat << resultado.densidade << ','
             << resultado.instancia << ','
             << escaparCsv(resultado.heuristica) << ','
             << resultado.num_cores << ','
             << std::fixed << std::setprecision(3) << resultado.tempo_ms << '\n';
    arquivo_.flush();

    return arquivo_.good();
}

void CsvWriter::fechar() {
    if (arquivo_.is_open()) {
        arquivo_.close();
    }
}

bool CsvWriter::escreverResultados(const std::string& caminho,
                                   const std::vector<BenchmarkResult>& resultados) {
    CsvWriter writer(caminho, true);
    if (!writer.aberto()) {
        return false;
    }
    for (const auto& resultado : resultados) {
        if (!writer.escrever(resultado)) {
            return false;
        }
    }
    return true;
}

bool CsvWriter::escreverResumo(const std::string& caminho,
                               const std::vector<BenchmarkSummary>& resumos) {
    std::ofstream stream;
    if (!abrirArquivoCsv(stream, caminho)) {
        return false;
    }

    stream << "n,densidade,heuristica,media_cores,media_tempo_ms\n";
    for (const auto& resumo : resumos) {
        stream << resumo.n << ','
               << std::defaultfloat << resumo.densidade << ','
               << escaparCsv(resumo.heuristica) << ','
               << std::fixed << std::setprecision(2) << resumo.media_cores << ','
               << std::fixed << std::setprecision(3) << resumo.media_tempo_ms << '\n';
    }
    stream.flush();

    return stream.good();
}
