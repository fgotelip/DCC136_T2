#!/usr/bin/env python3
# analisa execucoes (ig_completo, sem_grasp, sem_ig), compara com a literatura e roda wilcoxon
import os
import re
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
from scipy.stats import wilcoxon

# tabela 1 do artigo base (sbpo 2026): grupo -> (n_inst, best_bp24, best_ils, avg_bp24, avg_ils, t_bp24, t_ils)
TABELA_LIT = {
    16:  (12,  4305.0,  4305.0,  4305.0,  4305.0,   0.31,  1.56),
    19:  (12,  2208.0,  2208.0,  2208.0,  2208.0,   0.31,  2.09),
    20:  (12,  2289.0,  2289.0,  2289.0,  2289.0,   2.31,  2.01),
    21:  (12,  2173.0,  2173.0,  2173.0,  2173.0,   8.15,  2.84),
    22:  (24,  7179.0,  7179.0,  7179.0,  7179.0,  12.31,  6.50),
    23:  (12,  4176.0,  4176.0,  4176.0,  4176.0,   8.00,  4.14),
    40:  (12,  3925.0,  3921.0,  3930.4,  3921.0,  27.23, 11.19),
    45:  (12,  4411.0,  4405.0,  4420.4,  4405.0,  39.69, 16.30),
    50:  (36, 14153.0, 14125.0, 14177.4, 14125.0, 156.00, 58.61),
    51:  (12,  6385.0,  6367.0,  6396.2,  6367.0,  56.31, 21.43),
    55:  (48, 20843.0, 20760.0, 20900.4, 20763.7, 219.54, 91.91),
    60:  (24, 13592.0, 13534.0, 13629.4, 13536.2, 122.15, 51.73),
    65:  (12,  6567.0,  6467.0,  6637.6,  6472.0,  67.54, 33.72),
    70:  (12,  7179.0,  7110.0,  7209.2,  7113.1, 112.92, 49.59),
    76:  (24, 10368.0, 10005.0, 10443.2, 10021.5, 306.15, 96.73),
    101: (12,  5704.0,  5459.0,  5746.4,  5474.7, 344.31, 77.81),
}

VARIANTES = {
    "ig_completo": "resultados/ig_completo.csv",
    "sem_grasp": "resultados/sem_grasp.csv",
    "sem_ig": "resultados/sem_ig.csv",
}


def extrair_grupo(nome):
    m = re.search(r"-n(\d+)-", str(nome))
    return int(m.group(1)) if m else -1


def carregar_variante(caminho):
    df = pd.read_csv(caminho)
    df["grupo"] = df["instancia"].apply(extrair_grupo)
    inviaveis = df[df["viavel"] != 1]
    if not inviaveis.empty:
        print(f"AVISO [{caminho}]: {len(inviaveis)} execucao(oes) com viavel != 1")
    cont = df.groupby("instancia")["semente"].count()
    incompletas = cont[cont < 10]
    if not incompletas.empty:
        print(f"AVISO [{caminho}]: {len(incompletas)} instancia(s) com menos de 10 execucoes")
    return df


def resumir_por_grupo(df):
    por_inst = (
        df[df["viavel"] == 1]
        .groupby(["grupo", "instancia"], as_index=False)
        .agg(zbest=("custo", "min"), zavg=("custo", "mean"), desvio=("custo", "std"), tempo=("tempo", "mean"))
    )
    por_inst["desvio"] = por_inst["desvio"].fillna(0.0)
    viab = df.groupby(["grupo", "instancia"], as_index=False)["viavel"].mean()
    por_inst = por_inst.merge(viab, on=["grupo", "instancia"])

    grp = (
        por_inst.groupby("grupo", as_index=False)
        .agg(n_inst=("instancia", "count"), soma_zbest=("zbest", "sum"), soma_zavg=("zavg", "sum"),
             desvio_medio=("desvio", "mean"), tempo_medio=("tempo", "mean"), taxa_viavel=("viavel", "mean"))
        .sort_values("grupo")
    )
    glb = pd.DataFrame([{
        "grupo": "Global",
        "n_inst": int(grp["n_inst"].sum()),
        "soma_zbest": grp["soma_zbest"].sum(),
        "soma_zavg": grp["soma_zavg"].sum(),
        "desvio_medio": grp["desvio_medio"].mean(),
        "tempo_medio": grp["tempo_medio"].mean(),
        "taxa_viavel": grp["taxa_viavel"].mean(),
    }])
    tabela = pd.concat([grp, glb], ignore_index=True)
    return tabela, por_inst


def gerar_gap_literatura(grp_df, out_dir):
    linhas = []
    for _, row in grp_df.iterrows():
        g = row["grupo"]
        if g == "Global":
            bp_b = sum(v[1] for v in TABELA_LIT.values())
            il_b = sum(v[2] for v in TABELA_LIT.values())
            bp_m = sum(v[3] for v in TABELA_LIT.values())
            il_m = sum(v[4] for v in TABELA_LIT.values())
        elif g in TABELA_LIT:
            _, bp_b, il_b, bp_m, il_m, _, _ = TABELA_LIT[g]
        else:
            continue
        zb, zm = row["soma_zbest"], row["soma_zavg"]
        linhas.append({
            "grupo": g,
            "n_inst": int(row["n_inst"]),
            "best_bp24": bp_b,
            "best_ils26": il_b,
            "best_nosso": round(zb, 1),
            "gap_best_bp24_pct": round(100 * (zb - bp_b) / bp_b, 2),
            "gap_best_ils26_pct": round(100 * (zb - il_b) / il_b, 2),
            "avg_bp24": bp_m,
            "avg_ils26": il_m,
            "avg_nosso": round(zm, 1),
            "gap_avg_bp24_pct": round(100 * (zm - bp_m) / bp_m, 2),
            "gap_avg_ils26_pct": round(100 * (zm - il_m) / il_m, 2),
        })
    df_gap = pd.DataFrame(linhas)
    df_gap.to_csv(os.path.join(out_dir, "gap_literatura.csv"), index=False)
    with open(os.path.join(out_dir, "gap_literatura.md"), "w", encoding="utf-8") as f:
        f.write(df_gap.to_markdown(index=False) + "\n")


def rodar_wilcoxon(a_vals, b_vals, rotulo_a, rotulo_b):
    diff = np.asarray(a_vals, dtype=float) - np.asarray(b_vals, dtype=float)
    n_pares = len(diff)
    ganha_a = int(np.sum(diff < 0))
    ganha_b = int(np.sum(diff > 0))
    empates = int(np.sum(diff == 0))
    if np.all(diff == 0):
        return f"### {rotulo_a} vs {rotulo_b}\n- Pares: {n_pares} | Todas as diferencas sao zero (empate exato, p = 1.0000).\n"
    stat, pval = wilcoxon(diff)
    conclusao = "Diferenca estatisticamente significativa a 5%" if pval < 0.05 else "Sem diferenca estatisticamente significativa a 5%"
    return (
        f"### {rotulo_a} vs {rotulo_b}\n"
        f"- Pares: {n_pares} | Vitorias {rotulo_a}: {ganha_a} | Vitorias {rotulo_b}: {ganha_b} | Empates: {empates}\n"
        f"- Estatistica W = {stat:.2f} | p-valor = {pval:.6g} | {conclusao}\n"
    )


def plotar_tempo(grp_df, out_dir):
    sub = grp_df[grp_df["grupo"] != "Global"].copy()
    sub["grupo"] = sub["grupo"].astype(int)
    fig, ax = plt.subplots(figsize=(7.5, 4.2), dpi=300)
    ax.plot(sub["grupo"], sub["tempo_medio"], marker="o", color="#1E3A8A", linewidth=2.0)
    ax.set_xlabel("Porte da instancia (numero de nos)")
    ax.set_ylabel("Tempo medio de execucao (s)")
    ax.set_title("Escalabilidade do tempo medio por porte (IG completo)")
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    plt.tight_layout()
    fig.savefig(os.path.join(out_dir, "tempo_por_porte.png"), dpi=300)
    fig.savefig(os.path.join(out_dir, "tempo_por_porte.pdf"))
    plt.close(fig)


def plotar_comparacao(tabelas, out_dir):
    if len(tabelas) < 2:
        return
    fig, ax = plt.subplots(figsize=(7.8, 4.3), dpi=300)
    cores = {"ig_completo": "#1E3A8A", "sem_grasp": "#475569", "sem_ig": "#94A3B8"}
    for nome, df in tabelas.items():
        sub = df[df["grupo"] != "Global"].copy()
        sub["grupo"] = sub["grupo"].astype(int)
        ax.plot(sub["grupo"], sub["soma_zavg"], marker="o", label=nome, color=cores.get(nome, "#111827"))
    ax.set_xlabel("Porte da instancia (numero de nos)")
    ax.set_ylabel("Soma dos custos medios (z_avg)")
    ax.set_title("Comparacao de custo medio por porte entre variantes")
    ax.legend(frameon=False)
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    plt.tight_layout()
    fig.savefig(os.path.join(out_dir, "comparacao_variantes.png"), dpi=300)
    fig.savefig(os.path.join(out_dir, "comparacao_variantes.pdf"))
    plt.close(fig)


def main():
    out_dir = "resultados/analise"
    os.makedirs(out_dir, exist_ok=True)

    tabelas, por_inst_map = {}, {}
    for nome, caminho in VARIANTES.items():
        if not os.path.exists(caminho):
            print(f"Arquivo ausente (pulado): {caminho}")
            continue
        df = carregar_variante(caminho)
        tab, por_inst = resumir_por_grupo(df)
        tabelas[nome] = tab
        por_inst_map[nome] = por_inst
        tab.round(3).to_csv(os.path.join(out_dir, f"tabela_{nome}.csv"), index=False)
        with open(os.path.join(out_dir, f"tabela_{nome}.md"), "w", encoding="utf-8") as f:
            f.write(tab.round(3).to_markdown(index=False) + "\n")

    if not tabelas:
        print("Nenhum CSV de execucao encontrado em resultados/. Rode os experimentos antes.")
        return

    if "ig_completo" in tabelas:
        gerar_gap_literatura(tabelas["ig_completo"], out_dir)
        plotar_tempo(tabelas["ig_completo"], out_dir)
    plotar_comparacao(tabelas, out_dir)

    # wilcoxon pareado a 5% sobre z_avg por instancia
    blocos = ["# Testes de Wilcoxon Pareados (nivel de significancia 5%)\n"]
    lit_path = "resultados/literatura.csv" if os.path.exists("resultados/literatura.csv") else "literatura.csv"
    if "ig_completo" in por_inst_map:
        base = por_inst_map["ig_completo"]
        if os.path.exists(lit_path):
            lit = pd.read_csv(lit_path)
            m = base.merge(lit, on="instancia")
            blocos.append(rodar_wilcoxon(m["zavg"], m["media_lit"], "ig_completo", "literatura"))
        else:
            print("AVISO: literatura.csv nao encontrado; Wilcoxon contra literatura pulado (Gap por grupo gerado via Tabela 1).")

        for var in ["sem_grasp", "sem_ig"]:
            if var in por_inst_map:
                m = base.merge(por_inst_map[var], on="instancia", suffixes=("_base", "_var"))
                blocos.append(rodar_wilcoxon(m["zavg_base"], m["zavg_var"], "ig_completo", var))

    texto_w = "\n".join(blocos)
    with open(os.path.join(out_dir, "wilcoxon.md"), "w", encoding="utf-8") as f:
        f.write(texto_w)
    print("\n" + texto_w)
    print(f"Analise salva em {out_dir}/")


if __name__ == "__main__":
    main()
