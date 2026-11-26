#include "solucao.hpp"

Solucao::Solucao(const Instancia& i) : inst(&i) {
    rotas.assign(i.m, {});
    carga.assign(i.m, 0);
    custo_rota.assign(i.m, 0);
    rota_cliente.assign(i.n + 1, -1);
    visitas_fam.assign(i.n_fam, 0);
}

int Solucao::custo_de(const std::vector<int>& rota) const {
    if (rota.empty()) return 0;
    int soma = inst->d(0, rota.front()) + inst->d(rota.back(), 0);
    for (size_t k = 1; k < rota.size(); k++) soma += inst->d(rota[k - 1], rota[k]);
    return soma;
}

void Solucao::recalcular_rota(int r) {
    carga[r] = 0;
    for (int c : rotas[r]) {
        carga[r] += inst->dem_cliente[c];
        rota_cliente[c] = r;
    }
    custo -= custo_rota[r];
    custo_rota[r] = custo_de(rotas[r]);
    custo += custo_rota[r];
}

void Solucao::definir_rota(int r, const std::vector<int>& nova) {
    rotas[r] = nova;
    recalcular_rota(r);
}

void Solucao::inserir(int r, int pos, int c) {
    rotas[r].insert(rotas[r].begin() + pos, c);
    visitas_fam[inst->fam_cliente[c]]++;
    recalcular_rota(r);
}

void Solucao::remover(int r, int pos) {
    int c = rotas[r][pos];
    rotas[r].erase(rotas[r].begin() + pos);
    rota_cliente[c] = -1;
    visitas_fam[inst->fam_cliente[c]]--;
    recalcular_rota(r);
}

bool Solucao::viavel(std::string& motivo) const {
    const Instancia& I = *inst;
    if ((int)rotas.size() != I.m) { motivo = "numero de rotas diferente de m"; return false; }
    std::vector<int> vistos(I.n + 1, 0), visitas(I.n_fam, 0);
    int custo_calc = 0;
    for (int r = 0; r < I.m; r++) {
        int carga_calc = 0;
        for (int c : rotas[r]) {
            if (c < 1 || c > I.n) { motivo = "cliente invalido"; return false; }
            if (vistos[c]++) { motivo = "cliente visitado mais de uma vez"; return false; }
            carga_calc += I.dem_cliente[c];
            visitas[I.fam_cliente[c]]++;
        }
        if (carga_calc > I.Q) { motivo = "capacidade excedida na rota " + std::to_string(r); return false; }
        custo_calc += custo_de(rotas[r]);
    }
    for (int f = 0; f < I.n_fam; f++)
        if (visitas[f] != I.quota[f]) { motivo = "quota violada na familia " + std::to_string(f); return false; }
    if (custo_calc != custo) { motivo = "custo incremental diferente do recalculado"; return false; }
    return true;
}
