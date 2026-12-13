# Contratos del simulador

`POST /api/solve` recibe `problem`, `method` e `input`. La respuesta incluye estado, objetivo, identificadores, tiempo de cálculo y pasos de reproducción. Los tipos están en [src/contracts/index.ts](../src/contracts/index.ts).

| Problema | Métodos | Objetivo |
|---|---|---|
| `knapsack` | `exact`, `iterative` | Maximizar el poder dentro del presupuesto |
| `tsp` | `exact`, `iterative` | Minimizar la distancia del ciclo cerrado |
| `set-cover` | `exact`, `approximate`, `own` | Cubrir todas las habilidades con el menor equipo posible |

## TSP

`input.cities` contiene ciudades con `id` único, `name` y coordenadas numéricas `x`, `y`. El campo `input.startId` identifica una ciudad de esa lista. Se admite una ciudad y el límite es de diez. Una petición inválida devuelve HTTP 400 y una instancia válida que excede el máximo devuelve `status: "limit"`.

En una ejecución correcta, `solutionIds` empieza y termina en `startId`, `objectiveValue` es la distancia total y `executionTimeMs` mide la búsqueda en C++. Cada paso incluye `type`, `message`, los `ids` en orden, `totalDistance` y `operations` (vueltas completas evaluadas). Los eventos son `start`, `evaluate`, `new_best`, `visit` y `finish`.

La comparación de calidad requiere un óptimo conocido. El benchmark nativo se ejecuta por separado de las animaciones.
