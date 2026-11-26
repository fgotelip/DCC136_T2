#include "instancia.hpp"
#include <fstream>

bool Instancia::carregar(const std::string& caminho) {
    std::ifstream arq(caminho);
    if (!arq) return false;

    // nome sem diretorio e sem extensao
    nome = caminho.substr(caminho.find_last_of("/\\") + 1);
    nome = nome.substr(0, nome.find_last_of('.'));

    int total_visitas;
    arq >> n >> n_fam >> total_visitas >> Q >> m;
    tam_fam.resize(n_fam);
    quota.resize(n_fam);
    dem_fam.resize(n_fam);
    for (int& x : tam_fam) arq >> x;
    for (int& x : quota) arq >> x;
    for (int& x : dem_fam) arq >> x;

    dist.assign(n + 1, std::vector<int>(n + 1));
    for (auto& linha : dist)
        for (int& x : linha) arq >> x;
    for (int i = 0; i <= n; i++) dist[i][i] = 0;  // diagonal vem como -1

    // familias em blocos consecutivos de clientes
    fam_cliente.assign(n + 1, -1);
    dem_cliente.assign(n + 1, 0);
    membros.assign(n_fam, {});
    int c = 1;
    for (int f = 0; f < n_fam; f++)
        for (int k = 0; k < tam_fam[f]; k++, c++) {
            fam_cliente[c] = f;
            dem_cliente[c] = dem_fam[f];
            membros[f].push_back(c);
        }
    return bool(arq) && c == n + 1;
}
