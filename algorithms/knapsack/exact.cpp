
#include "knapsack.hpp"

#include <stdexcept>
#include <algorithm>

namespace avp::knapsack
{
    namespace
    {
        void search(
            const Instance& instance,
            std::size_t index,
            std::int64_t currentCost,
            std::int64_t currentPower,
            std::vector<std::size_t>& currentSelection,
            Solution& best,
            Trace* trace,
            std::uint64_t& evaluated,
            std::uint64_t sampleInterval)
        {
            ++best.operations;

            // Base case: evaluate a complete subset.
            if (index == instance.heroes.size())
            {
                if (trace)
                {
                    ++evaluated;

                    if (evaluated <= 8 ||
                        evaluated % sampleInterval == 0)
                    {
                        const bool feasible =
                            currentCost <= instance.budget;

                        trace->push_back({
                            feasible ? "evaluate" : "reject",

                            "Combinacion #" +
                            std::to_string(evaluated) +
                            (feasible
                                ? ": presupuesto valido"
                                : ": presupuesto excedido"),

                            currentSelection,
                            currentCost,
                            currentPower,
                            best.operations,
                            -1
                        });
                    }
                }

                if (currentCost <= instance.budget &&
                    currentPower > best.totalPower)
                {
                    best.totalCost = currentCost;
                    best.totalPower = currentPower;
                    best.selectedIndices = currentSelection;

                    if (trace)
                    {
                        trace->push_back({
                            "new_best",

                            "Nueva mejor solucion: " +
                            std::to_string(currentPower) +
                            " puntos",

                            currentSelection,
                            currentCost,
                            currentPower,
                            best.operations,
                            -1
                        });
                    }
                }

                return;
            }

            const Hero& hero = instance.heroes[index];

            // Option 1: include the hero.
            currentSelection.push_back(index);

            search(
                instance,
                index + 1,
                currentCost + hero.cost,
                currentPower + hero.power,
                currentSelection,
                best,
                trace,
                evaluated,
                sampleInterval
            );

            // Backtracking.
            currentSelection.pop_back();

            // Option 2: exclude the hero.
            search(
                instance,
                index + 1,
                currentCost,
                currentPower,
                currentSelection,
                best,
                trace,
                evaluated,
                sampleInterval
            );
        }

        Solution solve(
            const Instance& instance,
            Trace* trace)
        {
            if (instance.budget < 0)
            {
                throw std::invalid_argument(
                    "Budget cannot be negative"
                );
            }

            for (const Hero& hero : instance.heroes)
            {
                if (hero.cost <= 0 || hero.power < 0)
                {
                    throw std::invalid_argument(
                        "Invalid hero cost or power"
                    );
                }
            }

            Solution best;
            best.feasible = true;

            std::vector<std::size_t> currentSelection;

            currentSelection.reserve(
                instance.heroes.size()
            );

            std::uint64_t evaluated = 0;
            std::uint64_t sampleInterval = 1;

            if (trace)
            {
                trace->clear();

                const auto n = instance.heroes.size();

                if (n > 24)
                {
                    throw std::invalid_argument(
                        "Trace size limit exceeded"
                    );
                }

                const std::uint64_t totalSubsets =
                    1ULL << n;

                sampleInterval =
                    std::max<std::uint64_t>(
                        1,
                        totalSubsets / 16
                    );

                trace->push_back({
                    "start",
                    "Explorando " +
                    std::to_string(totalSubsets) +
                    " subconjuntos posibles",
                    {},
                    0,
                    0,
                    0,
                    -1
                });
            }

            search(
                instance,
                0,
                0,
                0,
                currentSelection,
                best,
                trace,
                evaluated,
                sampleInterval
            );

            if (trace)
            {
                trace->push_back({
                    "finish",

                    "Solucion optima encontrada. " +
                    std::to_string(evaluated) +
                    " subconjuntos evaluados",

                    best.selectedIndices,
                    best.totalCost,
                    best.totalPower,
                    best.operations,
                    -1
                });
            }

            return best;
        }
    }

    Solution solveExact(const Instance& instance)
    {
        return solve(instance, nullptr);
    }

    Solution solveExactTraced(
        const Instance& instance,
        Trace& trace)
    {
        return solve(instance, &trace);
    }
}
