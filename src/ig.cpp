#include "ig.hpp"
#include "construcao.hpp"
#include "vizinhancas.hpp"
#include <algorithm>
#include <chrono>
#include <climits>
#include <cmath>

namespace {

// escolhe o alfa da construcao com probabilidade proporcional a qualidade media de cada um
struct AlfaReativo {
    std::vector<double> alfas, prob, soma_custo;
    std::vector<int> usos;

    explicit AlfaReativo(const std::vector<double>& a)
        : alfas(a), prob(a.size(), 1.0 / a.size()), soma_custo(a.size(), 0), usos(a.size(), 0) {}

    int sortear(std::mt19937& rng) {
        std::discrete_distribution<int> dist(prob.begin(), prob.end());
        return dist(rng);
    }
    void registrar(int i, int custo) { soma_custo[i] += custo; usos[i]++; }
    void atualizar(int melhor_custo) {
        std::vector<double> q(alfas.size());
        double total = 0;
        for (size_t i = 0; i < alfas.size(); i++) {
            q[i] = usos[i] ? std::pow(melhor_custo / (soma_custo[i] / usos[i]), 10) : 1.0;
            total += q[i];
        }
        for (size_t i = 0; i < alfas.size(); i++) prob[i] = q[i] / total;
    }
};

// remove k clientes (sorteados ou de maior custo marginal) e reconstroi de forma gulosa
// devolve false se a reconstrucao nao achou solucao viavel
bool destruir_reconstruir(Solucao& s, const Parametros& p, std::mt19937& rng) {
    const Instancia& I = *s.inst;
    int visitados = 0;
    for (int v : s.visitas_fam) visitados += v;
    std::uniform_real_distribution<double> uniforme(0.0, 1.0);
    int k = std::max(1, (int)std::lround((p.k_min + (p.k_max - p.k_min) * uniforme(rng)) * visitados));

    for (int t = 0; t < k; t++, visitados--) {
        int rm = -1, pm = -1;
        if (uniforme(rng) < p.prob_aleatoria) {
            int alvo = rng() % visitados;
            for (int r = 0; r < I.m; r++) {
                if (alvo < (int)s.rotas[r].size()) { rm = r; pm = alvo; break; }
                alvo -= s.rotas[r].size();
            }
        } else {
            int pior = INT_MIN;
            for (int r = 0; r < I.m; r++) {
                const auto& rota = s.rotas[r];
                for (int pos = 0; pos < (int)rota.size(); pos++) {
                    int ant = pos == 0 ? 0 : rota[pos - 1];
                    int prox = pos + 1 == (int)rota.size() ? 0 : rota[pos + 1];
                    int c = rota[pos];
                    int marginal = I.d(ant, c) + I.d(c, prox) - I.d(ant, prox);
                    if (marginal > pior) { pior = marginal; rm = r; pm = pos; }
                }
            }
        }
        s.remover(rm, pm);
    }
    return completar(s, p.alfa_reconstrucao, rng);
}

}  // namespace

Resultado executar_ig(const Instancia& inst, const Parametros& p) {
    using relogio = std::chrono::steady_clock;
    auto inicio = relogio::now();
    auto tempo = [&] { return std::chrono::duration<double>(relogio::now() - inicio).count(); };

    std::mt19937 rng(p.semente);
    std::uniform_real_distribution<double> uniforme(0.0, 1.0);
    AlfaReativo alfa(p.alfas);
    Resultado res;
    res.melhor = Solucao(inst);

    while (tempo() < p.tempo_limite) {
        // solucao inicial: bpi aleatorizado (ou guloso se sem_grasp) + rvnd
        int ia = p.sem_grasp ? -1 : alfa.sortear(rng);
        double alfa_atual = p.sem_grasp ? 0.0 : p.alfas[ia];
        Solucao atual(inst);
        if (!construir_inicial(atual, alfa_atual, rng)) continue;
        rvnd(atual, rng);
        Solucao melhor_ciclo = atual;

        if (!p.sem_ig) {
            double T = p.T0;
            while (T > p.Tf && tempo() < p.tempo_limite) {
                Solucao cand = atual;
                if (destruir_reconstruir(cand, p, rng)) {
                    rvnd(cand, rng);
                    int delta = cand.custo - atual.custo;
                    if (delta < 0 || uniforme(rng) < std::exp(-delta / T)) atual = cand;
                    if (atual.custo < melhor_ciclo.custo) melhor_ciclo = atual;
                }  // reconstrucao inviavel: descarta
                T *= p.rho;
                res.iteracoes++;
            }
        } else {
            res.iteracoes++;
        }

        if (!p.sem_grasp) alfa.registrar(ia, melhor_ciclo.custo);
        res.reinicios++;
        if (!res.achou || melhor_ciclo.custo < res.melhor.custo) {
            res.melhor = melhor_ciclo;
            res.achou = true;
        }
        if (!p.sem_grasp && res.reinicios % p.bloco_alfa == 0) alfa.atualizar(res.melhor.custo);
    }
    res.tempo = tempo();
    return res;
}
