#pragma once
#include "solucao.hpp"
#include <random>
#include <vector>

// insere clientes pela melhor insercao paralela aleatorizada (RCL com alfa) ate cumprir as quotas
// serve tanto para a solucao inicial quanto para a reconstrucao do IG
// vagas (opcional) limita quantos clientes de cada familia entram em cada rota
bool completar(Solucao& s, double alfa, std::mt19937& rng,
               std::vector<std::vector<int>>* vagas = nullptr);

// solucao inicial viavel (BPI aleatorizado, com empacotamento previo se o BPI puro falhar)
bool construir_inicial(Solucao& s, double alfa, std::mt19937& rng);
