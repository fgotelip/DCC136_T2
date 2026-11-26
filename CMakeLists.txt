cmake_minimum_required(VERSION 3.16)
project(fcvrp_ig LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# build padrao em release (-O2)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "-O2")

add_executable(fcvrp
  src/main.cpp
  src/instancia.cpp
  src/solucao.cpp
  src/construcao.cpp
  src/vizinhancas.cpp
  src/ig.cpp)

target_compile_options(fcvrp PRIVATE -Wall -Wextra)
