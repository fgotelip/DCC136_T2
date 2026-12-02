#!/usr/bin/env python3
# calibracao por grade reduzida: 1 instancia por grafo (24), sementes diferentes das finais
import argparse
import csv
import glob
import itertools
import os
import statistics
import subprocess
from concurrent.futures import ThreadPoolExecutor, as_completed

CHAVES = ["rho", "kmax", "T0", "alfa"]  # alfa=reativo usa o alfa reativo do programa


def resolver_exe(caminho):
    candidatos = [caminho, caminho + ".exe", "build/fcvrp.exe", "build/Release/fcvrp.exe", "build/fcvrp"]
    for c in candidatos:
        if os.path.isfile(c):
            return c
    raise FileNotFoundError(f"executavel nao encontrado ({caminho}); compile antes com cmake")


def resolver_pasta(pasta):
    if os.path.isdir(pasta):
        return pasta
    alt = os.path.join("..", "Benchmark instances for the F-CVRP")
    if pasta == "instancias" and os.path.isdir(alt):
        return alt
    raise FileNotFoundError(f"pasta de instancias nao encontrada: {pasta}")


def escolher_instancias(pasta, padrao):
    por_grafo = {}
    for arq in sorted(glob.glob(os.path.join(pasta, padrao))):
        grafo = os.path.basename(arq).split("_")[1]  # ex: P-n16-k8
        por_grafo.setdefault(grafo, []).append(arq)
    return [arqs[len(arqs) // 2] for _, arqs in sorted(por_grafo.items())]  # a do meio de cada grafo


def tam_instancia(arq):
    with open(arq, encoding="utf-8") as f:
        return int(f.readline().split()[0]) + 1


def rodar(exe, arq, semente, tempo, config):
    args = [exe, arq, str(semente), f"tempo={tempo}"]
    for k, v in config.items():
        if not (k == "alfa" and v == "reativo"):
            args.append(f"{k}={v}")
    saida = subprocess.run(args, capture_output=True, text=True)
    if saida.returncode != 0 or not saida.stdout.strip():
        raise RuntimeError(f"falha em {arq} semente {semente}: {saida.stderr.strip()}")
    campos = saida.stdout.splitlines()[0].split(",")
    return float(campos[2]), campos[4] == "1"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default="build/fcvrp")
    ap.add_argument("--pasta", default="instancias")
    ap.add_argument("--padrao", default="fcvrp_P*.txt")
    ap.add_argument("--fator-tempo", type=float, default=0.1)  # segundos por no (o final usa 0.3)
    ap.add_argument("--sementes", type=int, nargs="+", default=[2001, 2002])
    ap.add_argument("--rho", nargs="+", default=["0.995", "0.998", "0.999"])
    ap.add_argument("--kmax", nargs="+", default=["0.10", "0.20", "0.30"])
    ap.add_argument("--T0", nargs="+", default=["10", "100"])
    ap.add_argument("--alfa", nargs="+", default=["reativo", "0.1"])
    ap.add_argument("--max-instancias", type=int, default=0)  # 0 = todas as 24
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 1)
    ap.add_argument("--saida", default="resultados/calibracao.csv")
    ap.add_argument("--simular", action="store_true")  # so mostra o tamanho e o tempo estimado
    a = ap.parse_args()

    pasta = resolver_pasta(a.pasta)
    instancias = escolher_instancias(pasta, a.padrao)
    if a.max_instancias:
        instancias = instancias[: a.max_instancias]
    grade = [dict(zip(CHAVES, v)) for v in itertools.product(a.rho, a.kmax, a.T0, a.alfa)]
    segundos = sum(a.fator_tempo * tam_instancia(i) for i in instancias) * len(a.sementes) * len(grade)
    print(f"{len(grade)} configs x {len(instancias)} instancias x {len(a.sementes)} sementes, "
          f"estimativa {segundos / 3600 / a.jobs:.2f} h com {a.jobs} job(s)")
    if a.simular:
        return

    exe = resolver_exe(a.exe)
    os.makedirs(os.path.dirname(a.saida) or ".", exist_ok=True)
    feitas = set()
    if os.path.exists(a.saida):
        with open(a.saida, encoding="utf-8") as f:
            feitas = {(l["rho"], l["kmax"], l["T0"], l["alfa"], l["instancia"], l["semente"])
                      for l in csv.DictReader(f)}

    tarefas = []
    for cfg in grade:
        for arq in instancias:
            nome = os.path.splitext(os.path.basename(arq))[0]
            for s in a.sementes:
                if (*(cfg[k] for k in CHAVES), nome, str(s)) not in feitas:
                    tarefas.append((cfg, arq, nome, s))

    novo = not os.path.exists(a.saida)
    with open(a.saida, "a", newline="", encoding="utf-8") as f, ThreadPoolExecutor(max_workers=a.jobs) as pool:
        w = csv.writer(f)
        if novo:
            w.writerow(CHAVES + ["instancia", "semente", "custo", "viavel"])
        futuros = {
            pool.submit(rodar, exe, t[1], t[3], round(a.fator_tempo * tam_instancia(t[1]), 3), t[0]): t
            for t in tarefas
        }
        for k, fut in enumerate(as_completed(futuros), 1):
            t = futuros[fut]
            custo, viavel = fut.result()
            w.writerow([*(t[0][c] for c in CHAVES), t[2], t[3], custo, int(viavel)])
            f.flush()
            if k % 50 == 0 or k == len(tarefas):
                print(f"{k}/{len(tarefas)}")

    # ranking: desvio percentual medio para o melhor custo visto por instancia
    with open(a.saida, encoding="utf-8") as f:
        linhas = list(csv.DictReader(f))
    melhor = {}
    for l in linhas:
        if l["viavel"] == "1":
            melhor[l["instancia"]] = min(melhor.get(l["instancia"], 1e18), float(l["custo"]))
    por_cfg = {}
    for l in linhas:
        chave = tuple(l[c] for c in CHAVES)
        desvio = 100 * (float(l["custo"]) - melhor[l["instancia"]]) / melhor[l["instancia"]] if l["viavel"] == "1" else 100
        por_cfg.setdefault(chave, []).append(desvio)
    ranking = sorted((statistics.mean(v), k) for k, v in por_cfg.items())
    caminho = os.path.splitext(a.saida)[0] + "_ranking.csv"
    with open(caminho, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(CHAVES + ["desvio_medio_pct"])
        for d, k in ranking:
            w.writerow(list(k) + [round(d, 4)])
    print("top 5 (desvio medio % para o melhor custo da calibracao):")
    for d, k in ranking[:5]:
        print(" ", dict(zip(CHAVES, k)), round(d, 4))


if __name__ == "__main__":
    main()
