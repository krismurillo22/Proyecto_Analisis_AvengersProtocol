
# Avengers Protocol

Proyecto universitario de Análisis de Algoritmos.

Simulación interactiva de problemas NP mediante una
interfaz temática inspirada en Avengers.

## Problemas implementados

- Avengers Recruitment: Knapsack 0/1.
- Global Rescue Protocol: Traveling Salesman Problem.
- Ultimate Avengers Team: Set Cover.

## Tecnologías

- React
- TypeScript
- Vite
- Node.js
- Express
- C++17
- CMake
- Ninja

## Requisitos

- Node.js y npm
- Compilador g++
- CMake
- Ninja

## Instalación

npm ci

## Compilar el motor C++

cmake -S algorithms -B algorithms/build -G Ninja -DCMAKE_BUILD_TYPE=Release

cmake --build algorithms/build

## Ejecutar el simulador

npm start

Abrir http://localhost:5173

## Arquitectura

React -> Express -> Motor C++ -> JSON -> React

## Estado de implementación

- Knapsack: conectado al motor C++.
- TSP: pendiente de integración C++.
- Set Cover: pendiente de integración C++.

## Experimentación académica

La carpeta algorithms/academic contiene pruebas,
benchmarks y resultados experimentales de Knapsack.

Estos archivos son opcionales y no son necesarios
para ejecutar el simulador.

Comparative Analysis permite importar los resultados
experimentales mediante archivos CSV.

## Aviso

Proyecto educativo no afiliado a Marvel.
