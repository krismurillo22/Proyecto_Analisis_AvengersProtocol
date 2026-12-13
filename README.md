# Avengers Protocol

Proyecto universitario de Análisis de Algoritmos.

Simulación interactiva de problemas NP mediante una interfaz temática inspirada en Avengers, orientada a la comparación de algoritmos, tiempos de ejecución y resultados.

## Problemas seleccionados

- **Avengers Recruitment:** Knapsack 0/1.
- **Global Rescue Protocol:** Traveling Salesman Problem (TSP).
- **Ultimate Avengers Team:** Set Cover.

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

- Node.js y npm.
- Compilador g++ compatible con C++17.
- CMake.
- Ninja.
- Git.

## Instalación

Desde la raíz del proyecto:

```bash
npm ci
```

## Compilar el motor C++

```bash
cmake -S algorithms -B algorithms/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DAVP_ACADEMIC=OFF
cmake --build algorithms/build
```

## Ejecutar el simulador

```bash
npm start
```

Abrir en el navegador:

http://localhost:5173

## Arquitectura

```text
React
  |
  v
Express API
  |
  v
Motor C++
  |
  v
Respuesta JSON
  |
  v
React
```

La interfaz web permite configurar las instancias, ejecutar los algoritmos y visualizar sus resultados.

## Algoritmos de Knapsack

### Fuerza bruta recursiva

Implementación del método clásico de búsqueda exhaustiva mediante decisiones de inclusión y exclusión de elementos.

Archivo: `algorithms/knapsack/exact.cpp`

### Fuerza bruta iterativa

Implementación alternativa mediante máscaras binarias para enumerar todas las combinaciones posibles.

Archivo: `algorithms/knapsack/iterative.cpp`

Ambos algoritmos obtienen soluciones óptimas y respetan las restricciones del problema Knapsack 0/1.

## Algoritmos de TSP

Global Rescue Protocol compara la búsqueda recursiva por permutaciones y la enumeración iterativa en orden lexicográfico. Ambas calculan la vuelta mínima desde la base elegida para mapas de hasta 10 ciudades.

El [módulo de TSP](algorithms/tsp/README.md) documenta el análisis de complejidad, las pruebas y el benchmark. Para comparar las mediciones, importar `algorithms/academic/results/tsp_comparison.csv` en Comparative Analysis.

## Algoritmos de Set Cover

### Fuerza bruta recursiva

Búsqueda exhaustiva por inclusión y exclusión de héroes; obtiene el equipo mínimo.

Archivo: `algorithms/set-cover/exact.cpp`

### Greedy Set Cover

Algoritmo aproximado clásico: recluta en cada ronda al héroe que cubre más habilidades pendientes.

Archivo: `algorithms/set-cover/approximate.cpp`

### Algoritmo propio: habilidad más escasa primero

Resuelve primero la habilidad que menos héroes tienen y al final retira a los héroes que sobran.

Archivo: `algorithms/set-cover/rarest_first.cpp`

Detalles y referencias en `algorithms/set-cover/README.md`.

## Experimentación académica

La carpeta `algorithms/academic` contiene las pruebas, los benchmarks y los resultados experimentales.

Estos archivos son independientes del simulador y su compilación es opcional.

### Compilar las pruebas académicas

```bash
cmake -S algorithms -B algorithms/build-academic -G Ninja -DCMAKE_BUILD_TYPE=Release -DAVP_ACADEMIC=ON
cmake --build algorithms/build-academic
```

### Ejecutar las pruebas

```bash
ctest --test-dir algorithms/build-academic --output-on-failure
```

### Validación de Knapsack

En Windows:

```powershell
.\algorithms\build-academic\bin\knapsack_validation_test.exe
```

### Ejecutar el benchmark de Knapsack

En Windows:

```powershell
.\algorithms\build-academic\bin\knapsack_benchmark.exe comparison
```

Los resultados se almacenan en:

```text
algorithms/academic/results/knapsack_exhaustive_comparison.csv
```

### Resultados de validación

- 10,000 instancias validadas correctamente.
- 100% de coincidencia en los valores óptimos.
- 160 ejecuciones experimentales.
- 80 comparaciones entre ambos algoritmos.
- Tamaños de entrada desde 8 hasta 22 elementos.

El módulo Comparative Analysis permite importar los resultados experimentales mediante archivos CSV.

## Estructura del proyecto

```text
AvengersProtocol/
├── algorithms/
│   ├── academic/
│   │   ├── benchmark/
│   │   ├── results/
│   │   └── tests/
│   ├── cli/
│   ├── common/
│   ├── knapsack/
│   ├── tsp/
│   ├── set-cover/
│   ├── third_party/
│   └── CMakeLists.txt
├── docs/
├── public/
├── server/
├── src/
├── package.json
└── README.md
```

## Estado de implementación

| Problema | Motor C++ | Integración web |
|---|---|---|
| Knapsack | Completado | Completado |
| TSP | Integrado | Integrado |
| Set Cover | Integrado | Integrado |

## Aviso

Proyecto exclusivamente educativo, no afiliado a Marvel.
