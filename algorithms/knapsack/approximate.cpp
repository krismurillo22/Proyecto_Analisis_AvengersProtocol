
#include "knapsack.hpp"

#include <algorithm>
#include <stdexcept>

namespace avp::knapsack
{
    namespace
    {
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

            Solution greedy;
            greedy.feasible = true;

            Solution bestSingle;
            bestSingle.feasible = true;

            std::uint64_t operations = 0;

            std::vector<std::size_t> indices;
            indices.reserve(instance.heroes.size());

            if (trace)
            {
                trace->clear();

                trace->push_back({
                    "start",
                    "Iniciando Modified Greedy",
                    {},
                    0,
                    0,
                    0,
                    -1
                });
            }

            // Identify individually feasible heroes.
            for (std::size_t i = 0;
                 i < instance.heroes.size(); ++i)
            {
                ++operations;

                const Hero& hero = instance.heroes[i];

                if (hero.cost <= instance.budget)
                {
                    indices.push_back(i);

                    if (hero.power > bestSingle.totalPower)
                    {
                        bestSingle.selectedIndices = {i};
                        bestSingle.totalCost = hero.cost;
                        bestSingle.totalPower = hero.power;
                    }
                }
                else if (trace)
                {
                    trace->push_back({
                        "reject",
                        hero.name +
                        ": costo superior al presupuesto",
                        {},
                        0,
                        0,
                        operations,
                        static_cast<int>(i)
                    });
                }
            }

            // Sort by power/cost ratio.
            std::sort(
                indices.begin(),
                indices.end(),
                [&](std::size_t a, std::size_t b)
                {
                    ++operations;

                    const Hero& first = instance.heroes[a];
                    const Hero& second = instance.heroes[b];

                    const std::int64_t left =
                        static_cast<std::int64_t>(first.power)
                        * second.cost;

                    const std::int64_t right =
                        static_cast<std::int64_t>(second.power)
                        * first.cost;

                    if (left != right)
                    {
                        return left > right;
                    }

                    return a < b;
                }
            );

            if (trace)
            {
                std::string message =
                    "Orden por poder/costo: ";

                for (std::size_t i = 0;
                     i < indices.size(); ++i)
                {
                    if (i > 0) message += " > ";

                    message +=
                        instance.heroes[indices[i]].name;
                }

                if (indices.empty())
                {
                    message += "sin candidatos factibles";
                }

                trace->push_back({
                    "sort",
                    message,
                    {},
                    0,
                    0,
                    operations,
                    -1
                });
            }

            // Build the greedy solution.
            for (std::size_t index : indices)
            {
                ++operations;

                const Hero& hero = instance.heroes[index];

                if (trace)
                {
                    trace->push_back({
                        "evaluate",

                        "Evaluando " + hero.name +
                        ". Presupuesto restante: " +
                        std::to_string(
                            instance.budget -
                            greedy.totalCost
                        ),

                        greedy.selectedIndices,
                        greedy.totalCost,
                        greedy.totalPower,
                        operations,
                        static_cast<int>(index)
                    });
                }

                if (greedy.totalCost + hero.cost
                    <= instance.budget)
                {
                    greedy.selectedIndices.push_back(index);

                    greedy.totalCost += hero.cost;
                    greedy.totalPower += hero.power;

                    if (trace)
                    {
                        trace->push_back({
                            "accept",
                            hero.name + " aceptado",
                            greedy.selectedIndices,
                            greedy.totalCost,
                            greedy.totalPower,
                            operations,
                            static_cast<int>(index)
                        });
                    }
                }
                else if (trace)
                {
                    trace->push_back({
                        "reject",
                        hero.name +
                        ": presupuesto insuficiente",
                        greedy.selectedIndices,
                        greedy.totalCost,
                        greedy.totalPower,
                        operations,
                        static_cast<int>(index)
                    });
                }
            }

            // Compare against the best single hero.
            const bool useSingle =
                bestSingle.totalPower > greedy.totalPower;

            if (trace)
            {
                trace->push_back({
                    "compare",

                    "Greedy: " +
                    std::to_string(greedy.totalPower) +
                    " pts vs mejor heroe individual: " +
                    std::to_string(bestSingle.totalPower) +
                    " pts",

                    greedy.selectedIndices,
                    greedy.totalCost,
                    greedy.totalPower,
                    operations,
                    -1
                });
            }

            Solution result =
                useSingle ? bestSingle : greedy;

            result.operations = operations;

            if (trace)
            {
                trace->push_back({
                    "finish",

                    useSingle
                        ? "Se elige el mejor heroe individual"
                        : "Se conserva la solucion Greedy",

                    result.selectedIndices,
                    result.totalCost,
                    result.totalPower,
                    operations,
                    -1
                });
            }

            return result;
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
