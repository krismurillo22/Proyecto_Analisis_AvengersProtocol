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

namespace avp::set_cover
{
    namespace
    {
        Solution solve(
            const Instance& instance,
            Trace* trace)
        {
            const auto required =
                uniqueSkills(instance.required);

            const auto table =
                buildTable(instance.heroes, required);

            const std::size_t heroCount = instance.heroes.size();
            const std::size_t skillCount = required.size();

            Solution solution;

            std::vector<bool> covered(skillCount, false);
            std::size_t pending = skillCount;

            auto record = [&](
                const std::string& type,
                const std::string& message,
                int candidate)
            {
                if (!trace) return;

                std::vector<std::string> names;

                for (std::size_t s = 0; s < skillCount; ++s)
                {
                    if (covered[s]) names.push_back(required[s]);
                }

                trace->push_back({
                    type,
                    message,
                    solution.selectedIndices,
                    names,
                    solution.operations,
                    candidate
                });
            };

            if (trace) trace->clear();

            record(
                "start",
                "Habilidades por cubrir: " +
                std::to_string(pending),
                -1
            );

            // ----- Parte 1: armar el equipo -----
            while (pending > 0)
            {
                // Paso 1: la habilidad pendiente mas escasa.
                std::size_t rareSkill = 0;
                std::size_t rareCount = heroCount + 1;

                for (std::size_t s = 0; s < skillCount; ++s)
                {
                    if (covered[s]) continue;

                    std::size_t count = 0;

                    for (std::size_t h = 0; h < heroCount; ++h)
                    {
                        ++solution.operations;
                        if (table[h][s]) ++count;
                    }

                    if (count < rareCount)
                    {
                        rareCount = count;
                        rareSkill = s;
                    }
                }

                // Nadie tiene esa habilidad: mision imposible.
                if (rareCount == 0)
                {
                    record(
                        "reject",
                        "Nadie tiene " + required[rareSkill] +
                        ". Mision imposible",
                        -1
                    );

                    solution.selectedIndices.clear();
                    covered.assign(skillCount, false);

                    record("finish", "Ningun equipo cubre todo", -1);

                    return solution;
                }

                record(
                    "evaluate",
                    "Habilidad mas dificil: " + required[rareSkill] +
                    " (" + std::to_string(rareCount) +
                    (rareCount == 1 ? " heroe)" : " heroes)"),
                    -1
                );

                // Paso 2: de quienes la tienen, el que mas cubre.
                std::size_t bestHero = 0;
                std::size_t bestGain = 0;

                for (std::size_t h = 0; h < heroCount; ++h)
                {
                    if (!table[h][rareSkill]) continue;

                    std::size_t gain = 0;

                    for (std::size_t s = 0; s < skillCount; ++s)
                    {
                        if (table[h][s] && !covered[s]) ++gain;
                    }

                    // En empate se queda el primero.
                    if (gain > bestGain)
                    {
                        bestGain = gain;
                        bestHero = h;
                    }
                }

                // Paso 3: reclutarlo.
                solution.selectedIndices.push_back(bestHero);
                pending -= bestGain;

                for (std::size_t s = 0; s < skillCount; ++s)
                {
                    if (table[bestHero][s]) covered[s] = true;
                }

                record(
                    "accept",
                    instance.heroes[bestHero].name +
                    " reclutado. Pendientes: " +
                    std::to_string(pending),
                    static_cast<int>(bestHero)
                );
            }

            // ----- Parte 2: sacar a los que sobran -----
            // Un heroe sobra si cada una de sus habilidades
            // ya la tiene otro miembro del equipo.
            auto& team = solution.selectedIndices;

            for (std::size_t i = 0; i < team.size(); )
            {
                bool extra = true;

                for (std::size_t s = 0; s < skillCount && extra; ++s)
                {
                    if (!table[team[i]][s]) continue;

                    bool someoneElse = false;

                    for (std::size_t j = 0; j < team.size(); ++j)
                    {
                        if (j != i && table[team[j]][s])
                        {
                            someoneElse = true;
                            break;
                        }
                    }

                    if (!someoneElse) extra = false;
                }

                if (extra)
                {
                    const std::size_t removed = team[i];
                    team.erase(team.begin() + i);

                    record(
                        "reject",
                        instance.heroes[removed].name +
                        " sobra y sale del equipo",
                        static_cast<int>(removed)
                    );
                }
                else
                {
                    ++i;
                }
            }

            solution.feasible = true;

            record(
                "finish",
                "Equipo completo. Heroes: " +
                std::to_string(team.size()),
                -1
            );

            return solution;
        }
    }

    Solution solveRarestFirst(const Instance& instance)
    {
        return solve(instance, nullptr);
    }

    Solution solveRarestFirstTraced(
        const Instance& instance,
        Trace& trace)
    {
        return solve(instance, &trace);
    }
}

