from pathlib import Path
import pandas as pd
import matplotlib.pyplot as plt

CSV_PATH = Path("results/benchmark_resultados.csv")
OUTPUT_DIR = Path("assets/graficos")
TABLE_CSV_PATH = Path("results/tabela_resumo.csv")
TABLE_MD_PATH = Path("results/tabela_resumo.md")


def main() -> None:
    if not CSV_PATH.exists():
        raise FileNotFoundError(
            f"Arquivo não encontrado: {CSV_PATH}. Execute o benchmark em C++ primeiro."
        )

    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)

    df = pd.read_csv(CSV_PATH)

    resumo = (
        df.groupby(["n", "heuristica"], as_index=False)
        .agg(
            media_cores=("num_cores", "mean"),
            media_tempo_ms=("tempo_ms", "mean"),
        )
        .sort_values(["n", "heuristica"])
    )

    resumo.to_csv(TABLE_CSV_PATH, index=False, float_format="%.6f")

    linhas_md = [
        "| n (Vértices) | Heurística | Média de Cores | Tempo Médio (ms) |",
        "|---:|---|---:|---:|",
    ]
    for _, row in resumo.iterrows():
        linhas_md.append(
            f"| {int(row['n'])} | {row['heuristica']} | "
            f"{row['media_cores']:.2f} | {row['media_tempo_ms']:.4f} |"
        )
    TABLE_MD_PATH.write_text("\n".join(linhas_md) + "\n", encoding="utf-8")

    plt.figure(figsize=(8, 5))
    for heuristica, grupo in resumo.groupby("heuristica"):
        plt.plot(grupo["n"], grupo["media_tempo_ms"], marker="o", label=heuristica)
    plt.title("Esforço Computacional: Tempo Médio × Dimensão do Grafo")
    plt.xlabel("Número de vértices (n)")
    plt.ylabel("Tempo médio de execução (ms)")
    plt.grid(True, linestyle="--", alpha=0.6)
    plt.legend()
    plt.tight_layout()
    plt.savefig(OUTPUT_DIR / "tempo_medio_por_n.png", dpi=300)
    plt.close()

    plt.figure(figsize=(8, 5))
    for heuristica, grupo in resumo.groupby("heuristica"):
        plt.plot(grupo["n"], grupo["media_cores"], marker="s", label=heuristica)
    plt.title("Qualidade da Solução: Número Médio de Cores × Dimensão do Grafo")
    plt.xlabel("Número de vértices (n)")
    plt.ylabel("Número médio de cores utilizadas")
    plt.grid(True, linestyle="--", alpha=0.6)
    plt.legend()
    plt.tight_layout()
    plt.savefig(OUTPUT_DIR / "cores_medias_por_n.png", dpi=300)
    plt.close()

    print(f"Gráficos salvos em: {OUTPUT_DIR}/")
    print(f"Tabelas salvas em: {TABLE_CSV_PATH} e {TABLE_MD_PATH}")


if __name__ == "__main__":
    main()
