#pragma once
#include <string>
#include <vector>

struct Instancia {
    std::string nome;
    int n = 0;                                  // clientes (sem o deposito 0)
    int n_fam = 0;
    int m = 0;                                  // maximo de rotas
    int Q = 0;                                  // capacidade
    std::vector<int> tam_fam, quota, dem_fam;   // por familia
    std::vector<int> fam_cliente, dem_cliente;  // por cliente (indice 1..n)
    std::vector<std::vector<int>> membros;      // clientes de cada familia
    std::vector<std::vector<int>> dist;         // (n+1) x (n+1)

    bool carregar(const std::string& caminho);
    int d(int a, int b) const { return dist[a][b]; }
};
