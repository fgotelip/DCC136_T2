#!/usr/bin/env python3
# roda o fcvrp em todas as instancias x sementes e grava csv (retoma de onde parou)
import argparse
import csv
import glob
import os
import statistics
import subprocess
from concurrent.futures import ThreadPoolExecutor

CAMPOS = ["instancia", "semente", "custo", "tempo", "viavel", "reinicios", "iteracoes"]


def rodar(exe, arquivo, semente, extras):
    saida = subprocess.run([exe, arquivo, str(semente)] + extras, capture_output=True, text=True)
    return saida.stdout.split("\n")[0].split(",")


def resumir(linhas, caminho):
    por_inst = {}
    for l in linhas:
        por_inst.setdefault(l["instancia"], []).append(l)
    with open(caminho, "w", newline="") as arq:
        w = csv.writer(arq)
        w.writerow(["instancia", "melhor", "media", "desvio", "tempo_medio", "taxa_viavel"])
        for nome, ls in sorted(por_inst.items()):
            custos = [float(l["custo"]) for l in ls if l["viavel"] == "1"]
            tempos = [float(l["tempo"]) for l in ls]
            w.writerow([nome,
                        min(custos) if custos else "",
                        round(statistics.mean(custos), 2) if custos else "",
                        round(statistics.pstdev(custos), 2) if custos else "",
                        round(statistics.mean(tempos), 2),
                        round(len(custos) / len(ls), 2)])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default="build/fcvrp")
    ap.add_argument("--pasta", default="instancias")
    ap.add_argument("--padrao", default="fcvrp_P*.txt")
    ap.add_argument("--execucoes", type=int, default=10)
    ap.add_argument("--semente-base", type=int, default=1000)  # execucao i usa semente_base + i
    ap.add_argument("--saida", default="resultados/execucoes.csv")
    ap.add_argument("--jobs", type=int, default=1)  # paralelo muda um pouco os tempos
    ap.add_argument("extras", nargs="*")  # repassados ao fcvrp (ex: tempo=10 rho=0.998)
    a = ap.parse_args()

    os.makedirs(os.path.dirname(a.saida) or ".", exist_ok=True)
    feitas = set()
    if os.path.exists(a.saida):
        with open(a.saida) as arq:
            feitas = {(l["instancia"], l["semente"]) for l in csv.DictReader(arq)}

    arquivos = sorted(glob.glob(os.path.join(a.pasta, a.padrao)))
    tarefas = []
    for arq in arquivos:
        nome = os.path.splitext(os.path.basename(arq))[0]
        for i in range(1, a.execucoes + 1):
            semente = a.semente_base + i
            if (nome, str(semente)) not in feitas:
                tarefas.append((arq, semente))
    print(f"{len(arquivos)} instancias, {len(tarefas)} execucoes pendentes")

    novo = not os.path.exists(a.saida)
    with open(a.saida, "a", newline="") as arq, ThreadPoolExecutor(a.jobs) as pool:
        w = csv.writer(arq)
        if novo:
            w.writerow(CAMPOS)
        futuros = [pool.submit(rodar, a.exe, f, s, a.extras) for f, s in tarefas]
        for k, fut in enumerate(futuros, 1):
            w.writerow(fut.result())
            arq.flush()
            if k % 50 == 0:
                print(f"{k}/{len(tarefas)}")

    with open(a.saida) as arq:
        linhas = list(csv.DictReader(arq))
    resumir(linhas, os.path.splitext(a.saida)[0] + "_resumo.csv")
    print("resumo gravado")


if __name__ == "__main__":
    main()
