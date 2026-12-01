from pathlib import Path
import matplotlib.pyplot as plt
from matplotlib.ticker import NullFormatter, ScalarFormatter
import pandas as pd

CSV_PATH = Path("results/benchmark_resultados.csv")
OUTPUT_DIR = Path("assets/graficos")
TABLE_CSV_PATH = Path("results/tabela_resumo.csv")
TABLE_MD_PATH = Path("results/tabela_resumo.md")

ESTILOS_HEURISTICA = {
    "DSATUR": {"color": "#1f77b4", "marker": "o"},
    "Greedy": {"color": "#ff7f0e", "marker": "s"},
    "WelshPowell": {"color": "#2ca02c", "marker": "^"},
}


def carregar_e_agregar(csv_path: Path) -> pd.DataFrame:
    """Lê os resultados brutos do benchmark e calcula as médias por (n, heurística)."""
    if not csv_path.exists():
        raise FileNotFoundError(
            f"Arquivo não encontrado: {csv_path}. Execute o benchmark em C++ primeiro."
        )

    df = pd.read_csv(csv_path)
    colunas_obrigatorias = {"n", "heuristica", "num_cores", "tempo_ms"}
    if not colunas_obrigatorias.issubset(df.columns):
        faltando = colunas_obrigatorias - set(df.columns)
        raise ValueError(f"Colunas ausentes no CSV: {sorted(faltando)}")

    return (
        df.groupby(["n", "heuristica"], as_index=False)
        .agg(
            media_cores=("num_cores", "mean"),
            media_tempo_ms=("tempo_ms", "mean"),
        )
        .sort_values(["n", "heuristica"])
    )


def exportar_tabelas(resumo: pd.DataFrame, csv_out: Path, md_out: Path) -> None:
    """Exporta a tabela consolidada em formatos CSV e Markdown."""
    csv_out.parent.mkdir(parents=True, exist_ok=True)
    resumo.to_csv(csv_out, index=False, float_format="%.6f")

    linhas_md = [
        "| n (Vértices) | Heurística | Média de Cores | Tempo Médio (ms) |",
        "|---:|---|---:|---:|",
    ]
    for _, row in resumo.iterrows():
        linhas_md.append(
            f"| {int(row['n'])} | {row['heuristica']} | "
            f"{row['media_cores']:.2f} | {row['media_tempo_ms']:.4f} |"
        )
    md_out.write_text("\n".join(linhas_md) + "\n", encoding="utf-8")


def _estilo_para(heuristica: str) -> dict:
    return ESTILOS_HEURISTICA.get(heuristica, {"marker": "o"})


def plotar_tempo_loglog(resumo: pd.DataFrame, output_path: Path) -> None:
    """Gera o gráfico de esforço computacional (tempo médio × n) em escala log-log."""
    fig, ax = plt.subplots(figsize=(8, 5))

    for heuristica, grupo in resumo.groupby("heuristica"):
        estilo = _estilo_para(str(heuristica))
        ax.plot(
            grupo["n"],
            grupo["media_tempo_ms"],
            linewidth=2,
            markersize=6,
            label=heuristica,
            **estilo,
        )

    ax.set_xscale("log")
    ax.set_yscale("log")

    dimensoes = sorted(resumo["n"].unique())
    ax.set_xticks(dimensoes)
    ax.get_xaxis().set_major_formatter(ScalarFormatter())
    ax.get_xaxis().set_minor_formatter(NullFormatter())

    ax.set_title("Esforço Computacional (Escala Log-Log): Tempo Médio × Dimensão do Grafo")
    ax.set_xlabel("Número de vértices (n) [escala log]")
    ax.set_ylabel("Tempo médio de execução (ms) [escala log]")
    ax.grid(True, which="major", linestyle="--", alpha=0.65)
    ax.grid(True, which="minor", linestyle=":", alpha=0.35)
    ax.legend()

    fig.tight_layout()
    fig.savefig(output_path, dpi=300)
    plt.close(fig)


def plotar_cores_medias(resumo: pd.DataFrame, output_path: Path) -> None:
    """Gera o gráfico de qualidade da solução (número médio de cores × n)."""
    fig, ax = plt.subplots(figsize=(8, 5))

    for heuristica, grupo in resumo.groupby("heuristica"):
        estilo = _estilo_para(str(heuristica))
        ax.plot(
            grupo["n"],
            grupo["media_cores"],
            linewidth=2,
            markersize=6,
            label=heuristica,
            **estilo,
        )

    ax.set_title("Qualidade da Solução: Número Médio de Cores × Dimensão do Grafo")
    ax.set_xlabel("Número de vértices (n)")
    ax.set_ylabel("Número médio de cores utilizadas")
    ax.grid(True, linestyle="--", alpha=0.6)
    ax.legend()

    fig.tight_layout()
    fig.savefig(output_path, dpi=300)
    plt.close(fig)


def main() -> None:
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)

    resumo = carregar_e_agregar(CSV_PATH)
    exportar_tabelas(resumo, TABLE_CSV_PATH, TABLE_MD_PATH)

    plotar_tempo_loglog(resumo, OUTPUT_DIR / "tempo_medio_por_n.png")
    plotar_cores_medias(resumo, OUTPUT_DIR / "cores_medias_por_n.png")

    print(f"Gráficos salvos em: {OUTPUT_DIR}/")
    print(f"Tabelas salvas em: {TABLE_CSV_PATH} e {TABLE_MD_PATH}")


if __name__ == "__main__":
    main()