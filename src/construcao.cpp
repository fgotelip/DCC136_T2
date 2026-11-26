#include "construcao.hpp"
#include <algorithm>
#include <climits>
#include <numeric>
#include <set>

namespace {

struct Candidato { int cliente, rota, pos, delta; };

// melhor posicao de insercao do cliente c entre todas as rotas
bool melhor_insercao(const Solucao& s, int c, const std::vector<std::vector<int>>* vagas, Candidato& melhor) {
    const Instancia& I = *s.inst;
    int dem = I.dem_cliente[c], f = I.fam_cliente[c];
    melhor = {c, -1, -1, INT_MAX};
    bool viu_vazia = false;
    for (int r = 0; r < I.m; r++) {
        const auto& rota = s.rotas[r];
        if (s.carga[r] + dem > I.Q) continue;
        if (vagas && (*vagas)[r][f] <= 0) continue;
        if (!vagas && rota.empty()) {  // rotas vazias sao equivalentes
            if (viu_vazia) continue;
            viu_vazia = true;
        }
        int tam = rota.size();
        for (int pos = 0; pos <= tam; pos++) {
            int ant = pos == 0 ? 0 : rota[pos - 1];
            int prox = pos == tam ? 0 : rota[pos];
            int delta = I.d(ant, c) + I.d(c, prox) - I.d(ant, prox);
            if (delta < melhor.delta) melhor = {c, r, pos, delta};
        }
    }
    return melhor.rota >= 0;
}

// busca para folgas minimas: preenche uma rota por vez escolhendo quantas visitas de cada familia entram nela
// estados (restante, rota) que falharam ficam memorizados
struct BuscaEmpacotamento {
    const Instancia& I;
    std::vector<std::vector<int>>& vagas;
    std::vector<int> ordem;  // ordem sorteada das familias
    std::set<std::vector<int>> falhou;
    long nos = 0;

    BuscaEmpacotamento(const Instancia& inst, std::vector<std::vector<int>>& v, std::mt19937& rng)
        : I(inst), vagas(v), ordem(inst.n_fam) {
        std::iota(ordem.begin(), ordem.end(), 0);
        std::shuffle(ordem.begin(), ordem.end(), rng);
    }

    bool rota(int r, std::vector<int>& resta, int demanda_resta) {
        if (demanda_resta == 0) return true;
        if (r == I.m || demanda_resta > (I.m - r) * I.Q) return false;
        std::vector<int> chave = resta;
        chave.push_back(r);
        if (falhou.count(chave)) return false;
        if (preencher(r, 0, 0, resta, demanda_resta)) return true;
        falhou.insert(chave);
        return false;
    }

    bool preencher(int r, size_t k, int carga, std::vector<int>& resta, int demanda_resta) {
        if (++nos > 3000000) return false;
        if (k == ordem.size()) return carga > 0 && rota(r + 1, resta, demanda_resta);
        int f = ordem[k], dem = I.dem_fam[f];
        for (int u = std::min(resta[f], (I.Q - carga) / dem); u >= 0; u--) {
            vagas[r][f] = u;
            resta[f] -= u;
            if (preencher(r, k + 1, carga + u * dem, resta, demanda_resta - u * dem)) return true;
            resta[f] += u;
        }
        vagas[r][f] = 0;
        return false;
    }
};

// distribui as visitas (familia, demanda) nas m rotas respeitando Q
// ffd com reparo por movimentos aleatorios entre rotas, e busca em profundidade se o reparo falhar
bool empacotar(const Instancia& I, std::vector<std::vector<int>>& vagas, std::mt19937& rng) {
    std::vector<int> item_fam;
    for (int f = 0; f < I.n_fam; f++) item_fam.insert(item_fam.end(), I.quota[f], f);
    std::shuffle(item_fam.begin(), item_fam.end(), rng);
    std::stable_sort(item_fam.begin(), item_fam.end(),
                     [&](int a, int b) { return I.dem_fam[a] > I.dem_fam[b]; });

    int n_itens = item_fam.size();
    std::vector<int> rota_item(n_itens), carga(I.m, 0);
    for (int i = 0; i < n_itens; i++) {
        int dem = I.dem_fam[item_fam[i]], destino = -1;
        for (int r = 0; r < I.m && destino < 0; r++)
            if (carga[r] + dem <= I.Q) destino = r;
        if (destino < 0) destino = std::min_element(carga.begin(), carga.end()) - carga.begin();
        rota_item[i] = destino;
        carga[destino] += dem;
    }

    auto excesso_de = [&](int c) { return std::max(0, c - I.Q); };
    int excesso = 0;
    for (int c : carga) excesso += excesso_de(c);

    // reparo: move ou troca itens a partir de rotas sobrecarregadas sem piorar o excesso
    for (int it = 0; it < 200000 && excesso > 0; it++) {
        int i = rng() % n_itens, r1 = rota_item[i], r2 = rng() % I.m;
        if (carga[r1] <= I.Q || r1 == r2) continue;
        int dem_i = I.dem_fam[item_fam[i]], dem_j = 0, j = -1;
        if (rng() % 2) {
            j = rng() % n_itens;
            if (rota_item[j] != r2) continue;
            dem_j = I.dem_fam[item_fam[j]];
        }
        int nova1 = carga[r1] - dem_i + dem_j, nova2 = carga[r2] + dem_i - dem_j;
        int novo = excesso - excesso_de(carga[r1]) - excesso_de(carga[r2]) + excesso_de(nova1) + excesso_de(nova2);
        if (novo > excesso) continue;
        carga[r1] = nova1;
        carga[r2] = nova2;
        rota_item[i] = r2;
        if (j >= 0) rota_item[j] = r1;
        excesso = novo;
    }
    vagas.assign(I.m, std::vector<int>(I.n_fam, 0));
    if (excesso > 0) {
        std::vector<int> resta = I.quota;
        int demanda_resta = 0;
        for (int f = 0; f < I.n_fam; f++) demanda_resta += I.quota[f] * I.dem_fam[f];
        BuscaEmpacotamento busca(I, vagas, rng);
        return busca.rota(0, resta, demanda_resta);
    }
    for (int i = 0; i < n_itens; i++) vagas[rota_item[i]][item_fam[i]]++;
    return true;
}

}  // namespace

bool completar(Solucao& s, double alfa, std::mt19937& rng, std::vector<std::vector<int>>* vagas) {
    const Instancia& I = *s.inst;
    std::vector<Candidato> candidatos, rcl;
    while (true) {
        candidatos.clear();
        bool faltam_visitas = false;
        for (int f = 0; f < I.n_fam; f++) {
            if (s.visitas_fam[f] >= I.quota[f]) continue;
            faltam_visitas = true;
            for (int c : I.membros[f]) {
                Candidato cand;
                if (s.rota_cliente[c] == -1 && melhor_insercao(s, c, vagas, cand)) candidatos.push_back(cand);
            }
        }
        if (!faltam_visitas) return true;
        if (candidatos.empty()) return false;  // nada cabe

        int menor = INT_MAX, maior = INT_MIN;
        for (const auto& cand : candidatos) {
            menor = std::min(menor, cand.delta);
            maior = std::max(maior, cand.delta);
        }
        double limite = menor + alfa * (maior - menor);
        rcl.clear();
        for (const auto& cand : candidatos)
            if (cand.delta <= limite) rcl.push_back(cand);

        const Candidato& escolhido = rcl[rng() % rcl.size()];
        s.inserir(escolhido.rota, escolhido.pos, escolhido.cliente);
        if (vagas) (*vagas)[escolhido.rota][I.fam_cliente[escolhido.cliente]]--;
    }
}

bool construir_inicial(Solucao& s, double alfa, std::mt19937& rng) {
    const Instancia& I = *s.inst;
    Solucao tentativa(I);
    if (completar(tentativa, alfa, rng)) {
        s = tentativa;
        return true;
    }
    // bpi puro falhou: define antes quantas visitas de cada familia vao em cada rota
    for (int t = 0; t < 20; t++) {
        std::vector<std::vector<int>> vagas;
        if (!empacotar(I, vagas, rng)) continue;
        Solucao guiada(I);
        if (completar(guiada, alfa, rng, &vagas)) {
            s = guiada;
            return true;
        }
    }
    return false;
}
