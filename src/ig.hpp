#pragma once
#include "solucao.hpp"
#include <vector>

struct Parametros {
    // aceitacao por simulated annealing
    double T0 = 100, Tf = 0.0001, rho = 0.998;
    // destruicao do ig
    double k_min = 0.05, k_max = 0.20;  // fracao dos visitados removida
    double prob_aleatoria = 0.5;        // chance de remover um cliente sorteado (senao o de maior custo marginal)
    double alfa_reconstrucao = 0.0;     // 0 guloso
    // construcao inicial (alfa reativo)
    std::vector<double> alfas = {0.0, 0.1, 0.2, 0.3, 0.5};
    int bloco_alfa = 5;                 // reinicios entre atualizacoes das probabilidades
    // execucao
    double tempo_limite = 30;
    unsigned semente = 1001;
    // variantes teste estatísico
    bool sem_grasp = false;             // construcao gulosa pura (alfa = 0)
    bool sem_ig = false;                // apenas construcao aleatorizada + rvnd (sem destruicao e sem sa)
};

struct Resultado {
    Solucao melhor;
    bool achou = false;
    double tempo = 0;
    long iteracoes = 0;
    int reinicios = 0;
};

// iterated greedy: destroi k clientes, reconstroi de forma gulosa, refina com rvnd e decide por sa
// quando a temperatura esfria, reinicia de uma solucao inicial aleatorizada ate o limite de tempo
Resultado executar_ig(const Instancia& inst, const Parametros& p);
