#pragma once
#include "solucao.hpp"
#include <random>

constexpr int NUM_VIZINHANCAS = 9;

// 0 swap(1,1)  1 swap(2,1)  2 swap(2,2)  3 shift(1,0)  4 shift(2,0)
// 5 exchange   6 reinsercao 7 or-opt2    8 membroswap*
// aplica o melhor movimento de melhora e devolve true se melhorou
bool aplicar_vizinhanca(int id, Solucao& s);

// busca local: vizinhanca sorteada da lista, lista volta completa a cada melhora
void rvnd(Solucao& s, std::mt19937& rng);
