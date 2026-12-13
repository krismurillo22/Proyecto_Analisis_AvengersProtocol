# Set Cover

Encontrar la menor cantidad de héroes que cubra todas las habilidades requeridas.

n = héroes, m = habilidades requeridas, s = habilidades del héroe que más requeridas tiene.

## Exacto: fuerza bruta (`exact.cpp`)

Por cada héroe se prueban dos opciones: incluirlo o excluirlo. Al decidir todos,
se revisa si el equipo cubre todo y se conserva el más pequeño.

- Tiempo: O(2^n · n · m)
- Límite en el simulador: 20 héroes
