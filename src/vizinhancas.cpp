#include "vizinhancas.hpp"
#include <algorithm>
#include <numeric>

namespace {

using Rota = std::vector<int>;

// no na posicao i da rota (fora dos limites e o deposito)
int no(const Rota& rota, int i) { return (i < 0 || i >= (int)rota.size()) ? 0 : rota[i]; }

int demanda_seg(const Instancia& I, const Rota& rota, int ini, int tam) {
    int soma = 0;
    for (int k = ini; k < ini + tam; k++) soma += I.dem_cliente[rota[k]];
    return soma;
}

// swap(a,b) entre duas rotas, ou shift(a,0) quando b == 0
// delta so com os arcos de fronteira (arcos internos dos segmentos se cancelam)
bool inter_rota(Solucao& s, int a, int b) {
    const Instancia& I = *s.inst;
    int melhor = 0, r1m = -1, r2m = -1, im = 0, jm = 0;
    for (int r1 = 0; r1 < I.m; r1++) {
        const Rota& rota1 = s.rotas[r1];
        int tam1 = rota1.size();
        for (int r2 = 0; r2 < I.m; r2++) {
            if (r1 == r2 || (a == b && r1 > r2)) continue;
            const Rota& rota2 = s.rotas[r2];
            int tam2 = rota2.size();
            if (tam2 < b) continue;
            int ultimo_j = (b == 0) ? tam2 : tam2 - b;
            for (int i = 0; i + a <= tam1; i++) {
                int dem_a = demanda_seg(I, rota1, i, a);
                int ant1 = no(rota1, i - 1), prox1 = no(rota1, i + a);
                int a0 = rota1[i], a1 = rota1[i + a - 1];
                int base = -I.d(ant1, a0) - I.d(a1, prox1);
                for (int j = 0; j <= ultimo_j; j++) {
                    int dem_b = b ? demanda_seg(I, rota2, j, b) : 0;
                    if (s.carga[r1] - dem_a + dem_b > I.Q || s.carga[r2] - dem_b + dem_a > I.Q) continue;
                    int ant2 = no(rota2, j - 1), prox2 = no(rota2, j + b);
                    int delta = base + I.d(ant2, a0) + I.d(a1, prox2);
                    if (b == 0) {
                        delta += I.d(ant1, prox1) - I.d(ant2, prox2);
                    } else {
                        int b0 = rota2[j], b1 = rota2[j + b - 1];
                        delta += I.d(ant1, b0) + I.d(b1, prox1) - I.d(ant2, b0) - I.d(b1, prox2);
                    }
                    if (delta < melhor) { melhor = delta; r1m = r1; r2m = r2; im = i; jm = j; }
                }
            }
        }
    }
    if (r1m < 0) return false;

    const Rota& rota1 = s.rotas[r1m];
    const Rota& rota2 = s.rotas[r2m];
    Rota seg_a(rota1.begin() + im, rota1.begin() + im + a);
    Rota seg_b(rota2.begin() + jm, rota2.begin() + jm + b);
    Rota nova1(rota1.begin(), rota1.begin() + im);
    nova1.insert(nova1.end(), seg_b.begin(), seg_b.end());
    nova1.insert(nova1.end(), rota1.begin() + im + a, rota1.end());
    Rota nova2(rota2.begin(), rota2.begin() + jm);
    nova2.insert(nova2.end(), seg_a.begin(), seg_a.end());
    nova2.insert(nova2.end(), rota2.begin() + jm + b, rota2.end());
    s.definir_rota(r1m, nova1);
    s.definir_rota(r2m, nova2);
    return true;
}

// tipo 0 exchange, 1 reinsercao, 2 or-opt2 (rotas curtas: reavalia o custo da rota inteira)
bool intra_rota(Solucao& s, int tipo) {
    int melhor = 0, rm = -1;
    Rota melhor_rota;
    for (int r = 0; r < s.inst->m; r++) {
        const Rota& rota = s.rotas[r];
        int tam = rota.size();
        auto testar = [&](const Rota& cand) {
            int delta = s.custo_de(cand) - s.custo_rota[r];
            if (delta < melhor) { melhor = delta; rm = r; melhor_rota = cand; }
        };
        if (tipo == 0) {
            for (int i = 0; i < tam; i++)
                for (int j = i + 1; j < tam; j++) {
                    Rota cand = rota;
                    std::swap(cand[i], cand[j]);
                    testar(cand);
                }
        } else if (tipo == 1) {
            for (int i = 0; i < tam; i++)
                for (int j = 0; j < tam; j++) {
                    if (i == j) continue;
                    Rota cand = rota;
                    int c = cand[i];
                    cand.erase(cand.begin() + i);
                    cand.insert(cand.begin() + j, c);
                    testar(cand);
                }
        } else {
            for (int i = 0; i + 1 < tam; i++)
                for (int j = 0; j <= tam - 2; j++) {
                    if (i == j) continue;
                    Rota cand = rota;
                    int c1 = cand[i], c2 = cand[i + 1];
                    cand.erase(cand.begin() + i, cand.begin() + i + 2);
                    cand.insert(cand.begin() + j, {c1, c2});
                    testar(cand);
                }
        }
    }
    if (rm < 0) return false;
    s.definir_rota(rm, melhor_rota);
    return true;
}

// troca um cliente visitado por um nao visitado da mesma familia
// o novo entra na melhor posicao de qualquer rota (inclusive a mesma)
bool member_swap(Solucao& s) {
    const Instancia& I = *s.inst;
    int melhor = 0, rm = -1, im = 0, c2m = 0, tm = 0, pm = 0;
    for (int r = 0; r < I.m; r++) {
        const Rota& rota = s.rotas[r];
        for (int i = 0; i < (int)rota.size(); i++) {
            int c1 = rota[i], f = I.fam_cliente[c1];
            int ant1 = no(rota, i - 1), prox1 = no(rota, i + 1);
            int ganho = I.d(ant1, prox1) - I.d(ant1, c1) - I.d(c1, prox1);
            Rota sem = rota;  // rota sem c1, usada quando o novo entra na mesma rota
            sem.erase(sem.begin() + i);
            for (int c2 : I.membros[f]) {
                if (s.rota_cliente[c2] != -1) continue;
                for (int t = 0; t < I.m; t++) {
                    if (t != r && s.carga[t] + I.dem_fam[f] > I.Q) continue;
                    const Rota& alvo = (t == r) ? sem : s.rotas[t];
                    for (int pos = 0; pos <= (int)alvo.size(); pos++) {
                        int ant = no(alvo, pos - 1), prox = no(alvo, pos);
                        int delta = ganho + I.d(ant, c2) + I.d(c2, prox) - I.d(ant, prox);
                        if (delta < melhor) { melhor = delta; rm = r; im = i; c2m = c2; tm = t; pm = pos; }
                    }
                }
            }
        }
    }
    if (rm < 0) return false;
    s.remover(rm, im);
    s.inserir(tm, pm, c2m);
    return true;
}

}  // namespace

bool aplicar_vizinhanca(int id, Solucao& s) {
    switch (id) {
        case 0: return inter_rota(s, 1, 1);
        case 1: return inter_rota(s, 2, 1);
        case 2: return inter_rota(s, 2, 2);
        case 3: return inter_rota(s, 1, 0);
        case 4: return inter_rota(s, 2, 0);
        case 5: return intra_rota(s, 0);
        case 6: return intra_rota(s, 1);
        case 7: return intra_rota(s, 2);
        default: return member_swap(s);
    }
}

void rvnd(Solucao& s, std::mt19937& rng) {
    std::vector<int> lista(NUM_VIZINHANCAS);
    std::iota(lista.begin(), lista.end(), 0);
    while (!lista.empty()) {
        int k = rng() % lista.size();
        if (aplicar_vizinhanca(lista[k], s)) {
            lista.resize(NUM_VIZINHANCAS);
            std::iota(lista.begin(), lista.end(), 0);
        } else {
            lista.erase(lista.begin() + k);
        }
    }
}
