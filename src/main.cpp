#include "ig.hpp"
#include "instancia.hpp"
#include <iostream>
#include <string>

// uso: ./fcvrp <instancia> <semente> [tempo_s] [chave=valor ...]
// chaves: tempo T0 Tf rho kmin kmax paleat alfa_rec alfa bloco sem_grasp sem_ig
// saida: linha csv (nome,semente,custo,tempo,viavel,reinicios,iteracoes) e as rotas
int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "uso: " << argv[0] << " <instancia> <semente> [tempo_s] [chave=valor ...]\n";
        return 1;
    }
    Instancia inst;
    if (!inst.carregar(argv[1])) {
        std::cerr << "erro ao ler a instancia " << argv[1] << "\n";
        return 1;
    }

    Parametros p;
    p.semente = std::stoul(argv[2]);
    p.tempo_limite = 0.3 * (inst.n + 1);  // 0,3 s por no
    for (int i = 3; i < argc; i++) {
        std::string arg = argv[i];
        size_t igual = arg.find('=');
        if (igual == std::string::npos) { p.tempo_limite = std::stod(arg); continue; }
        std::string chave = arg.substr(0, igual);
        double valor = std::stod(arg.substr(igual + 1));
        if (chave == "tempo") p.tempo_limite = valor;
        else if (chave == "T0") p.T0 = valor;
        else if (chave == "Tf") p.Tf = valor;
        else if (chave == "rho") p.rho = valor;
        else if (chave == "kmin") p.k_min = valor;
        else if (chave == "kmax") p.k_max = valor;
        else if (chave == "paleat") p.prob_aleatoria = valor;
        else if (chave == "alfa_rec") p.alfa_reconstrucao = valor;
        else if (chave == "alfa") p.alfas = {valor};  // alfa fixo
        else if (chave == "bloco") p.bloco_alfa = (int)valor;
        else if (chave == "sem_grasp") p.sem_grasp = (valor != 0);
        else if (chave == "sem_ig") p.sem_ig = (valor != 0);
        else { std::cerr << "chave desconhecida: " << chave << "\n"; return 1; }
    }

    Resultado res = executar_ig(inst, p);
    std::string motivo;
    bool viavel = res.achou && res.melhor.viavel(motivo);
    std::cout << inst.nome << "," << p.semente << "," << (res.achou ? res.melhor.custo : -1) << ","
              << res.tempo << "," << (viavel ? 1 : 0) << "," << res.reinicios << "," << res.iteracoes << "\n";
    if (res.achou && !viavel) std::cerr << "solucao inviavel: " << motivo << "\n";
    if (res.achou) {
        int num = 0;
        for (const auto& rota : res.melhor.rotas) {
            if (rota.empty()) continue;
            std::cout << "rota " << ++num << " (carga " << res.melhor.carga[&rota - &res.melhor.rotas[0]] << "): 0";
            for (int c : rota) std::cout << " " << c;
            std::cout << " 0\n";
        }
    }
    return 0;
}
