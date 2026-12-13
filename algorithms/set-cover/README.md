# Set Cover

Encontrar la menor cantidad de héroes que cubra todas las habilidades requeridas.

n = héroes, m = habilidades requeridas, s = habilidades del héroe que más requeridas tiene.

## Exacto: fuerza bruta (`exact.cpp`)

Por cada héroe se prueban dos opciones: incluirlo o excluirlo. Al decidir todos,
se revisa si el equipo cubre todo y se conserva el más pequeño.

- Tiempo: O(2^n · n · m)
- Límite en el simulador: 20 héroes

## Aproximado: Greedy Set Cover (`approximate.cpp`)

1. Contar cuántas habilidades nuevas aporta cada héroe.
2. Reclutar al que más aporte (en empate, el primero de la lista).
3. Repetir hasta cubrir todo. Si nadie aporta, la misión es imposible.

- Tiempo: O(min(n, m) · n · m)
- Garantía: |Greedy| <= H(s) · |Óptimo|, con H(s) = 1 + 1/2 + ... + 1/s

## Propio: habilidad más escasa primero (`rarest_first.cpp`)

Idea: si una habilidad la tiene un solo héroe, ese héroe debe ir sí o sí.
Por eso conviene resolver primero lo más difícil de conseguir.

1. Buscar la habilidad pendiente que menos héroes tienen.
2. Entre los héroes que la tienen, reclutar al que cubre más pendientes.
3. Repetir hasta cubrir todo. Si una habilidad no la tiene nadie, la misión es imposible.
4. Limpieza: sacar del equipo a quien sobre (todas sus habilidades ya las tiene otro compañero).

- Tiempo: O(m · m · n). Hay como máximo m rondas y en cada una se cuenta cada habilidad en cada héroe.
- No tiene garantía demostrada. Falla cuando todas las habilidades son igual de escasas:
  A = {1, 2, 3}, B = {1, 4, 6}, C = {5, 6}, D = {2, 3, 4, 5}.
  Elige A, B y C (3 héroes); el óptimo es B + D (2). Greedy sí acierta aquí.
- En las pruebas (500 casos al azar), encontró el óptimo en 227 de 228 casos con solución; Greedy, en 220.

## Referencias

- D. S. Johnson (1974). Approximation algorithms for combinatorial problems.
  Journal of Computer and System Sciences, 9(3).
- V. Chvátal (1979). A Greedy Heuristic for the Set-Covering Problem.
  Mathematics of Operations Research, 4(3).
- N. E. Young (2008). Greedy Set-Cover Algorithms. Encyclopedia of Algorithms.
  https://www.cs.ucr.edu/~neal/Young08SetCover.pdf

## Pruebas y resultados

    cmake -S algorithms -B algorithms/build-academic -G Ninja -DCMAKE_BUILD_TYPE=Release -DAVP_ACADEMIC=ON
    cmake --build algorithms/build-academic
    algorithms/build-academic/bin/set_cover_test
    algorithms/build-academic/bin/set_cover_benchmark

El benchmark se ejecuta desde la raíz del proyecto y genera
`algorithms/academic/results/set_cover_comparison.csv`.