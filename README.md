# F-CVRP com Iterated Greedy (DCC136)

Meta-heurística **IG** (Iterated Greedy) para o Problema de Roteamento de Veículos Capacitado com Famílias.
O IG é o algoritmo central: o GRASP entra só como construção aleatorizada (BPI com RCL e α reativo)
e o RVND (9 vizinhanças) como busca local; a aceitação é por simulated annealing.

## Compilar

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build

## Rodar uma instância

    ./build/fcvrp instancias/fcvrp_P-n22-k2_2_2_3.txt 1001            # tempo padrão: 0,3 s por nó
    ./build/fcvrp instancias/fcvrp_P-n22-k2_2_2_3.txt 1001 10         # 10 s
    ./build/fcvrp instancias/fcvrp_P-n22-k2_2_2_3.txt 1001 rho=0.999 kmax=0.3 alfa=0.1

Saída: linha CSV `instancia,semente,custo,tempo,viavel,reinicios,iteracoes` e as rotas.
Chaves aceitas: `tempo T0 Tf rho kmin kmax paleat alfa_rec alfa bloco`.

## Experimentos (288 instâncias do conjunto P x 10 sementes)

    python3 scripts/rodar_experimentos.py --jobs 4
    python3 scripts/rodar_experimentos.py --execucoes 3 tempo=5 --saida resultados/teste.csv

Grava `resultados/execucoes.csv` e `resultados/execucoes_resumo.csv` (melhor, média, desvio, tempo, taxa de viabilidade).
Retoma de onde parou se o CSV já existir. A execução i usa a semente 1000+i.
Sequencial leva cerca de 11,6 h (0,3 s por nó); `--jobs` paraleliza, mas pode alterar levemente os tempos.

## Estrutura

    src/instancia    leitura (famílias em blocos consecutivos de clientes)
    src/solucao      rotas, cargas, custos e validação independente (viavel)
    src/construcao   BPI aleatorizado (completar), empacotamento FFD + reparo/busca para folgas mínimas
    src/vizinhancas  swap(1,1) swap(2,1) swap(2,2) shift(1,0) shift(2,0) exchange reinserção or-opt2 membroswap*, RVND
    src/ig           destruição/reconstrução, aceitação SA, reinícios, alfa reativo
    src/main         linha de comando

## Calibração (grade reduzida)

    python3 scripts/calibrar.py --simular           # mostra o tamanho da grade e o tempo estimado
    python3 scripts/calibrar.py --jobs 4

Usa 1 instância por grafo (24, a do meio de cada grafo) e sementes 2001, 2002 (diferentes das finais).
Grade padrão: rho {0.995, 0.998, 0.999} x kmax {0.10, 0.20, 0.30} x T0 {10, 100} x alfa {reativo, 0.1},
com 0,1 s por nó (36 configurações, cerca de 2,3 h em 1 núcleo, 0,6 h com 4).
Grava `resultados/calibracao.csv` e `resultados/calibracao_ranking.csv` (desvio médio % para o melhor custo visto por instância).
Os valores da grade podem ser trocados por argumento, por exemplo `--rho 0.997 0.998 --kmax 0.15 0.25`.
