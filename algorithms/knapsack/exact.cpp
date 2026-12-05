
#include "knapsack.hpp"

#include <stdexcept>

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
            Solution& best)
        {
            ++best.operations;

            // Caso base: todos los heroes evaluados.
            if (index == instance.heroes.size())
            {
                if (currentCost <= instance.budget &&
                    currentPower > best.totalPower)
                {
                    best.totalCost = currentCost;
                    best.totalPower = currentPower;
                    best.selectedIndices = currentSelection;
                }

                return;
            }

            const Hero& hero = instance.heroes[index];

            // Opcion 1: incluir al heroe.
            currentSelection.push_back(index);

            search(
                instance,
                index + 1,
                currentCost + hero.cost,
                currentPower + hero.power,
                currentSelection,
                best
            );

            // Backtracking: deshacer la seleccion.
            currentSelection.pop_back();

            // Opcion 2: excluir al heroe.
            search(
                instance,
                index + 1,
                currentCost,
                currentPower,
                currentSelection,
                best
            );
        }
    }

    Solution solveExact(const Instance& instance)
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
        currentSelection.reserve(instance.heroes.size());

        search(
            instance,
            0,
            0,
            0,
            currentSelection,
            best
        );

        return best;
    }
}
