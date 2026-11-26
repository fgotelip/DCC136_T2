#pragma once
#include "instancia.hpp"
#include <string>
#include <vector>

struct Solucao {
    const Instancia* inst = nullptr;
    std::vector<std::vector<int>> rotas;  // so clientes, deposito implicito nas pontas
    std::vector<int> carga, custo_rota;
    std::vector<int> rota_cliente;        // -1 se nao visitado
    std::vector<int> visitas_fam;
    int custo = 0;

    Solucao() = default;
    explicit Solucao(const Instancia& i);

    int custo_de(const std::vector<int>& rota) const;
    void definir_rota(int r, const std::vector<int>& nova);  // so para movimentos que preservam os clientes
    void inserir(int r, int pos, int c);
    void remover(int r, int pos);
    bool viavel(std::string& motivo) const;  // confere tudo do zero

private:
    void recalcular_rota(int r);
};
