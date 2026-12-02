# F-CVRP com Iterated Greedy (DCC136)

Meta-heurística **IG** (*Iterated Greedy*) para o Problema de Roteamento de Veículos Capacitado com Famílias (F-CVRP).
O IG é o algoritmo central: mecânicas do GRASP (construção BPI aleatorizada com RCL e $\alpha$ reativo) e do ILS (busca local RVND com 9 vizinhanças) reforçam o IG, com aceitação por Simulated Annealing.

## Compilar

### Linux / macOS (CMake)

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build

### Windows (MSYS2 / MinGW64)

    mkdir build -Force
    g++ -O2 -std=c++17 -Wall -Wextra src/main.cpp src/instancia.cpp src/solucao.cpp src/construcao.cpp src/vizinhancas.cpp src/ig.cpp -o build/fcvrp.exe

## Rodar uma instância

    ./build/fcvrp instancias/fcvrp_P-n22-k2_2_2_3.txt 1001            # tempo padrão: 0,3 s por nó
    ./build/fcvrp instancias/fcvrp_P-n22-k2_2_2_3.txt 1001 10         # 10 s
    ./build/fcvrp instancias/fcvrp_P-n22-k2_2_2_3.txt 1001 rho=0.999 kmax=0.3 alfa=0.1

Saída: linha CSV `instancia,semente,custo,tempo,viavel,reinicios,iteracoes` e as rotas.
Chaves aceitas: `tempo T0 Tf rho kmin kmax paleat alfa_rec alfa bloco sem_grasp sem_ig`.

## Variantes para Teste Estatístico

    ./build/fcvrp instancias/fcvrp_P-n22-k2_2_2_3.txt 1001 sem_grasp=1
    ./build/fcvrp instancias/fcvrp_P-n22-k2_2_2_3.txt 1001 sem_ig=1

- `sem_grasp=1`: construção inicial gulosa pura ($\alpha = 0$, sem RCL e sem $\alpha$ reativo), mantendo IG + RVND + SA.
- `sem_ig=1`: remove destruição/reconstrução e SA, executando apenas construção aleatorizada (RCL + $\alpha$ reativo) + RVND.

## Instâncias

As 288 instâncias do conjunto `P` (`fcvrp_P*.txt`) estão disponíveis em `https://familytsp.rd.ciencias.ulisboa.pt/cftsp-instances/` e devem ficar em `instancias/` (ou em `../Benchmark instances for the F-CVRP`, detectado automaticamente pelos scripts sem caminhos absolutos).

## Execução 

No Windows (PowerShell), o script abaixo compila em Release, registra o hardware em `resultados/hardware.txt` e executa calibração, bateria completa (2.880 execuções) e análise estatística usando 6 *jobs* paralelos:

    powershell -ExecutionPolicy Bypass -File scripts/rodar_tudo_paralelo.ps1 -Jobs 6

Ou etapa por etapa:

    python scripts/calibrar.py --simular --jobs 6
    python scripts/calibrar.py --jobs 6
    python scripts/rodar_experimentos.py --jobs 6 --saida resultados/ig_completo.csv
    python scripts/rodar_experimentos.py --jobs 6 --saida resultados/sem_grasp.csv sem_grasp=1
    python scripts/rodar_experimentos.py --jobs 6 --saida resultados/sem_ig.csv sem_ig=1
    python scripts/analisar.py

Os resultados de execução são gravados em `resultados/` (`*.csv` e `*_resumo.csv`) com retomada automática em caso de interrupção. A análise estatística (tabelas por porte, comparação com a Tabela 1 da literatura, gráficos de escalabilidade e teste de Wilcoxon pareado a 5%) é salva em `resultados/analise/`.

## Estrutura

    src/instancia    leitura (famílias em blocos consecutivos de clientes)
    src/solucao      rotas, cargas, custos e validação independente (viavel)
    src/construcao   BPI aleatorizado (completar), empacotamento FFD + reparo/busca para folgas mínimas
    src/vizinhancas  swap(1,1) swap(2,1) swap(2,2) shift(1,0) shift(2,0) exchange reinserção or-opt2 membroswap*, RVND
    src/ig           destruição/reconstrução, aceitação SA, reinícios, alfa reativo e variantes
    src/main         linha de comando
    scripts/         calibrar.py, rodar_experimentos.py, analisar.py e rodar_tudo_paralelo.ps1
