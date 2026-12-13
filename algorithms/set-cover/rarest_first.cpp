#include "set_cover.hpp"

// Mi algoritmo: "Primero la habilidad mas dificil".
//
// Idea: si una habilidad la tiene un solo heroe, ese heroe
// tiene que ir si o si. Por eso, en cada ronda:
//   1. Busco la habilidad pendiente que menos heroes tienen.
//   2. Entre los heroes que la tienen, elijo al que cubre
//      mas habilidades pendientes.
//   3. Lo recluto y repito hasta cubrir todo.
// Al final reviso el equipo y saco a quien sobre.

