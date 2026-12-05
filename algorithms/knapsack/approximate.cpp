
#include "knapsack.hpp"

#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace avp::knapsack
{
    Solution solveApproximate(const Instance& instance)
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

        // Identificar heroes factibles.
        for (std::size_t i = 0;
             i < instance.heroes.size(); ++i)
        {
            ++operations;

            const Hero& hero = instance.heroes[i];

            if (hero.cost <= instance.budget)
            {
                indices.push_back(i);

                // Mejor heroe individual.
                if (hero.power > bestSingle.totalPower)
                {
                    bestSingle.selectedIndices = {i};
                    bestSingle.totalCost = hero.cost;
                    bestSingle.totalPower = hero.power;
                }
            }
        }

        // Ordenar por relacion poder/costo.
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

        // Construir solucion Greedy.
        for (std::size_t index : indices)
        {
            ++operations;

            const Hero& hero = instance.heroes[index];

            if (greedy.totalCost + hero.cost
                <= instance.budget)
            {
                greedy.selectedIndices.push_back(index);

                greedy.totalCost += hero.cost;
                greedy.totalPower += hero.power;
            }
        }

        // Modified Greedy: elegir la mejor alternativa.
        Solution result =
            bestSingle.totalPower > greedy.totalPower
            ? bestSingle
            : greedy;

        result.operations = operations;

        return result;
    }
}
