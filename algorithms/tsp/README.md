# Global Rescue Protocol · TSP

El mapa representa ciudades por su identificador y sus coordenadas. Una ruta válida sale de la base elegida, visita cada otra ciudad una vez y regresa al origen. La distancia se mide en unidades del mapa. Por ejemplo, la vuelta por los puntos `(0, 0) → (3, 0) → (3, 4) → (0, 0)` mide 12.

## Cómo se calcula el óptimo

[Instance](instance.cpp) valida de 1 a 10 ciudades, identificadores únicos, una base existente y coordenadas finitas. Dos ciudades distintas pueden coincidir y el tramo entre ellas mide cero. Con una sola ciudad, el ciclo es `[base, base]` y mide cero.

La instancia prepara una matriz simétrica de distancias euclidianas y una ruta con la base fija en ambos extremos. Los índices interiores empiezan ordenados. [Search](search.hpp) suma los tramos de cada vuelta completa y conserva la primera ruta de menor distancia encontrada. En caso de empate pueden resultar válidas rutas distintas.

- **Referencia recursiva** (`exact`). Se elige la siguiente ciudad entre las que quedan, se intercambia con la de la posición actual y se repite sobre el resto. Al regresar se deshace el intercambio. Cada rama fija un destino distinto en esa posición. [Implementación](exact.cpp)
- **Alternativa iterativa** (`iterative`). A partir de la primera permutación se busca desde la derecha el sufijo descendente. Se intercambia el índice anterior al sufijo con su sucesor más pequeño disponible y se invierte el sufijo. Así se obtiene la permutación siguiente en orden lexicográfico. La búsqueda termina cuando todo el interior está en orden descendente. [Implementación](iterative.cpp)

La recursión visita una vez cada orden posible de las ciudades interiores. La iteración recorre esos mismos órdenes desde el menor hasta el mayor, sin saltos. Por eso ambas consideran exactamente `(n − 1)!` vueltas, incluidas las dos orientaciones de cada ciclo, y el menor valor encontrado es óptimo. Con 7 ciudades se evalúan 720 vueltas. Con 10 se evalúan 362 880.

Preparar la matriz requiere **Θ(n²)** de tiempo y memoria. Cada evaluación suma los `n` tramos, incluido el regreso. Ambos métodos tardan **Θ(n · (n − 1)!)** en la búsqueda y usan **Θ(n²)** de memoria total por la matriz. La ruta actual y la mejor ocupan Θ(n). El método recursivo usa además una pila de profundidad O(n). El iterativo utiliza espacio auxiliar constante para generar el siguiente orden.

## Ejecución y pruebas

Desde la raíz, con C++17, CMake y Ninja disponibles en la terminal:

```sh
cmake -S algorithms -B algorithms/build-academic -G Ninja -DCMAKE_BUILD_TYPE=Release -DAVP_ACADEMIC=ON
cmake --build algorithms/build-academic
ctest --test-dir algorithms/build-academic -R TspTest --output-on-failure
./algorithms/build-academic/bin/tsp_benchmark
```

En Windows con MinGW se puede agregar `-DCMAKE_EXE_LINKER_FLAGS=-static` a la configuración de CMake si hay DLL de otros compiladores en el PATH. Para el simulador, usar el directorio `algorithms/build` indicado en el [README del proyecto](../../README.md).

[Las pruebas](../academic/tests/tsp_test.cpp) verifican el cierre del ciclo, la base elegida, cada visita, la suma de distancias y la cantidad de permutaciones. Cubren el cuadrado de lado 10 con las cuatro bases, distancias fraccionarias, puntos coincidentes, una y dos ciudades, el límite de tamaño y entradas inválidas. También contrastan 70 instancias reproducibles de 2 a 8 ciudades con una referencia de prueba que utiliza `std::next_permutation` y calcula distancias a partir de las coordenadas.

La interfaz usa `POST /api/solve`. El motor primero cronometra la búsqueda. Después repite la misma ejecución con eventos y comprueba la ruta, la distancia y el número de vueltas evaluadas. El mapa muestra una muestra de las candidatas, mejoras y el recorrido óptimo por tramos. La velocidad de reproducción es independiente del tiempo medido.

## Comparación experimental

[El benchmark](../academic/benchmark/tsp_benchmark.cpp) genera diez mapas por tamaño de 4 a 10 ciudades. Cada semilla es `2026 + 1000 × n + repetición`, con repeticiones de 1 a 10. Se usa `std::mt19937` con coordenadas enteras en los intervalos [15, 785] y [15, 385]. La base es la ciudad 0. Los dos métodos reciben el mismo objeto de entrada y la misma matriz. Se alterna cuál se ejecuta primero.

El cronómetro de C++ mide la búsqueda tras un calentamiento. La generación de datos, la matriz, la traza, el transporte HTTP y las validaciones quedan fuera de la medición. Para reducir el efecto de la resolución del reloj en mapas pequeños se promedian `max(1, floor(20 000 / (n − 1)!))` ejecuciones por medición. La columna `runs` registra ese número y `routes` cuenta las vueltas por ejecución.

**Equipo de la muestra.** Intel Core Ultra 7 258V, 32 GB de RAM, Windows x64 (compilación 26300), GCC 16.2.0 de MSYS2 UCRT64. Compilación Release con `-O3 -DNDEBUG` y enlace estático.

Tiempos en milisegundos por búsqueda. Cada fila resume diez mapas. [Datos completos](../academic/results/tsp_comparison.csv)

| Ciudades | Vueltas | Rec. mín. | Rec. media | Rec. máx. | Iter. mín. | Iter. media | Iter. máx. |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 4 | 6 | 0.000148 | 0.000241 | 0.000285 | 0.000108 | 0.000170 | 0.000236 |
| 5 | 24 | 0.000288 | 0.000427 | 0.000742 | 0.000188 | 0.000247 | 0.000364 |
| 6 | 120 | 0.001078 | 0.001970 | 0.002144 | 0.000647 | 0.001149 | 0.001241 |
| 7 | 720 | 0.006230 | 0.008640 | 0.012189 | 0.003933 | 0.006001 | 0.009400 |
| 8 | 5 040 | 0.061700 | 0.105857 | 0.124600 | 0.031000 | 0.053173 | 0.063667 |
| 9 | 40 320 | 0.503900 | 0.799740 | 0.983900 | 0.254800 | 0.404050 | 0.499300 |
| 10 | 362 880 | 6.715300 | 8.065020 | 10.381500 | 3.424900 | 4.093610 | 4.682300 |

En los 70 pares, ambos métodos produjeron recorridos válidos y coincidieron en la distancia mínima con una tolerancia de `1e-9`. El iterativo obtuvo el menor tiempo medio en los siete tamaños de esta muestra. Con 10 ciudades su media fue 4.094 ms frente a 8.065 ms del recursivo. Al pasar de 9 a 10 ciudades, ambos evaluaron nueve veces más rutas. El costo factorial limita el tamaño de las instancias incluso con la mejora observada en el tiempo medio.

El archivo `tsp_comparison.csv` se importa en **Comparative Analysis**. Debe mostrar 140 ejecuciones, 70 pares y una brecha del 0 % para estos datos. Al repetir el experimento se regeneran los mapas con las semillas indicadas y los tiempos varían con el entorno.

## Referencias

Las dos implementaciones se escribieron para este proyecto. Las referencias describen los algoritmos. La función estándar de permutaciones se usa únicamente en las pruebas.

- IIT Kharagpur. *CS29003 Algorithms Laboratory*, 23 de septiembre de 2015, parte 1, búsqueda exhaustiva recursiva de recorridos de TSP. [Material de laboratorio](https://cse.iitkgp.ac.in/~abhij/course/lab/Algo1/Autumn15/TSP.pdf#page=1)
- Isabela Drămnesc, West University of Timișoara. *Graph Theory and Combinatorics, Lecture 2*, 8 de octubre de 2018, generación de permutaciones en orden lexicográfico. [Presentación](https://staff.fmi.uvt.ro/~isabela.dramnesc/GTC/Lecture2_GTC.pdf#page=25)
