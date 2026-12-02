# orquestrador paralelo (6 nucleos/6 threads) para calibracao, experimentos finais e analise
param(
    [ValidateSet("calibrar", "experimentos", "variantes", "analisar", "tudo")]
    [string]$Etapa = "tudo",
    [int]$Jobs = 6
)

$ErrorActionPreference = "Stop"
$Raiz = Split-Path -Parent $PSScriptRoot
Set-Location $Raiz

# garante g++ do msys2 no path caso nao esteja na sessao atual
if (-not (Get-Command g++ -ErrorAction SilentlyContinue) -and (Test-Path "C:\msys64\ucrt64\bin\g++.exe")) {
    $env:Path = "C:\msys64\ucrt64\bin;" + $env:Path
}

# compila em modo release (-O2)
New-Item -ItemType Directory -Force -Path "build", "resultados" | Out-Null
if (Get-Command cmake -ErrorAction SilentlyContinue) {
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
} else {
    g++ -O2 -std=c++17 -Wall -Wextra src/main.cpp src/instancia.cpp src/solucao.cpp src/construcao.cpp src/vizinhancas.cpp src/ig.cpp -o build/fcvrp.exe
}

# registra hardware da maquina para o relatorio
$cpu = Get-CimInstance Win32_Processor | Select-Object -First 1 Name, NumberOfCores, NumberOfLogicalProcessors
$ramGb = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB, 2)
$os = (Get-CimInstance Win32_OperatingSystem).Caption
@(
    "CPU: $($cpu.Name)"
    "Nucleos: $($cpu.NumberOfCores) | Threads: $($cpu.NumberOfLogicalProcessors)"
    "RAM: $ramGb GB"
    "SO: $os"
    "Jobs paralelos: $Jobs"
) | Set-Content -Path "resultados/hardware.txt" -Encoding UTF8
Write-Host "Hardware salvo em resultados/hardware.txt"

if ($Etapa -in @("calibrar", "tudo")) {
    Write-Host "`n=== Etapa 1: Calibracao ($Jobs jobs) ==="
    python scripts/calibrar.py --jobs $Jobs
}

if ($Etapa -in @("experimentos", "tudo")) {
    Write-Host "`n=== Etapa 2: Versao completa (288 x 10 = 2880 execucoes, $Jobs jobs) ==="
    python scripts/rodar_experimentos.py --jobs $Jobs --saida resultados/ig_completo.csv
}

if ($Etapa -in @("variantes", "tudo")) {
    Write-Host "`n=== Etapa 3: Variantes de ablacao ($Jobs jobs) ==="
    python scripts/rodar_experimentos.py --jobs $Jobs --saida resultados/sem_grasp.csv sem_grasp=1
    python scripts/rodar_experimentos.py --jobs $Jobs --saida resultados/sem_ig.csv sem_ig=1
}

if ($Etapa -in @("analisar", "tudo")) {
    Write-Host "`n=== Etapa 4: Analise estatistica e graficos ==="
    python scripts/analisar.py
}
