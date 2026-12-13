#include "set_cover.hpp"

namespace avp::set_cover
{
    namespace
    {
        Solution solve(const Instance& instance, Trace* trace)
        {
            const std::vector<std::string> required =
                uniqueSkills(instance.required);
            const CoverageTable table =
                buildTable(instance.heroes, required);

            std::vector<bool> covered(required.size(), false);
            std::vector<bool> selected(instance.heroes.size(), false);
            Solution solution;

            if (trace)
            {
                trace->clear();
                trace->push_back({
                    "start",
                    "Algoritmo greedy: selecciona el heroe con mayor cobertura",
                    {},
                    {},
                    0,
                    -1
                });
            }

            if (required.empty())
            {
                solution.feasible = true;
                if (trace)
                {
                    trace->push_back({
                        "finish",
                        "No se requieren habilidades",
                        {},
                        {},
                        solution.operations,
                        -1
                    });
                }
                return solution;
            }

            while (true)
            {
                bool allCovered = true;
                std::size_t remaining = 0;
                for (std::size_t skill = 0; skill < required.size(); ++skill)
                {
                    if (!covered[skill])
                    {
                        allCovered = false;
                        ++remaining;
                    }
                }

                if (allCovered)
                {
                    solution.feasible = true;
                    break;
                }

                std::size_t candidate = instance.heroes.size();
                std::size_t candidateGain = 0;

                for (std::size_t hero = 0; hero < instance.heroes.size(); ++hero)
                {
                    if (selected[hero]) continue;

                    ++solution.operations;
                    std::size_t gain = 0;
                    for (std::size_t skill = 0;
                         skill < required.size();
                         ++skill)
                    {
                        if (!covered[skill] && table[hero][skill])
                        {
                            ++gain;
                        }
                    }

                    if (gain > candidateGain)
                    {
                        candidateGain = gain;
                        candidate = hero;
                    }
                }

                if (candidate == instance.heroes.size() || candidateGain == 0)
                {
                    break;
                }

                selected[candidate] = true;
                solution.selectedIndices.push_back(candidate);

                std::vector<std::string> newlyCovered;
                for (std::size_t skill = 0;
                     skill < required.size();
                     ++skill)
                {
                    if (!covered[skill] && table[candidate][skill])
                    {
                        covered[skill] = true;
                        newlyCovered.push_back(required[skill]);
                    }
                }

                std::vector<std::string> coveredNames;
                for (std::size_t skill = 0;
                     skill < required.size();
                     ++skill)
                {
                    if (covered[skill])
                    {
                        coveredNames.push_back(required[skill]);
                    }
                }

                if (trace)
                {
                    trace->push_back({
                        "select",
                        "Selecciona " +
                            instance.heroes[candidate].name +
                            "; cubre " +
                            std::to_string(newlyCovered.size()) +
                            " habilidades pendientes",
                        solution.selectedIndices,
                        coveredNames,
                        solution.operations,
                        static_cast<int>(candidate)
                    });
                }
            }

            if (trace)
            {
                std::vector<std::string> coveredNames;
                for (std::size_t skill = 0;
                     skill < required.size();
                     ++skill)
                {
                    if (covered[skill])
                    {
                        coveredNames.push_back(required[skill]);
                    }
                }

                trace->push_back({
                    "finish",
                    solution.feasible
                        ? "Equipo aproximado encontrado"
                        : "No es posible cubrir todas las habilidades",
                    solution.selectedIndices,
                    coveredNames,
                    solution.operations,
                    -1
                });
            }

            return solution;
        }
    }

    Solution solveApproximate(const Instance& instance)
    {
        return solve(instance, nullptr);
    }

    Solution solveApproximateTraced(
        const Instance& instance,
        Trace& trace)
    {
        return solve(instance, &trace);
    }
}