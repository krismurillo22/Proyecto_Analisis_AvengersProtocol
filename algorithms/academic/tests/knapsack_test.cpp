
#include <iostream>
#include <cmath>
#include <stdexcept>

#include "knapsack.hpp"
#include "../common/timer.hpp"

int main()
{
    using namespace avp::knapsack;
    using namespace avp::common;

    Instance instance{
        {
            {"IM", "Iron Man", 28, 96},
            {"CA", "Captain America", 18, 82},
            {"TH", "Thor", 30, 98},
            {"HK", "Hulk", 26, 94},
            {"BW", "Black Widow", 12, 68},
            {"SM", "Spider-Man", 17, 85},
            {"DS", "Doctor Strange", 29, 97},
            {"BP", "Black Panther", 16, 80}
        },
        90
    };

    Timer timer;

    Solution result = solveExact(instance);

    const double elapsed = timer.elapsedMs();

    std::cout << "================================\n";
    std::cout << " AVENGERS RECRUITMENT - EXACT\n";
    std::cout << "================================\n";

    std::cout << "Budget: "
              << instance.budget << "\n";

    std::cout << "Selected heroes:\n";

    std::int64_t verifiedCost = 0;
    std::int64_t verifiedPower = 0;

    std::vector<bool> seen(instance.heroes.size(), false);

    for (std::size_t index : result.selectedIndices)
    {
        if (index >= instance.heroes.size() || seen[index])
        {
            std::cerr << "Invalid selection\n";
            return 1;
        }

        seen[index] = true;

        const Hero& hero = instance.heroes[index];

        verifiedCost += hero.cost;
        verifiedPower += hero.power;

        std::cout << " - " << hero.name << "\n";
    }

    std::cout << "Total cost: "
              << result.totalCost << "\n";

    std::cout << "Total power: "
              << result.totalPower << "\n";

    std::cout << "Operations: "
              << result.operations << "\n";

    std::cout << "Elapsed time: "
              << elapsed << " ms\n";

    if (!result.feasible ||
        result.totalPower != 409 ||
        result.totalCost != 89 ||
        result.totalCost != verifiedCost ||
        result.totalPower != verifiedPower ||
        result.totalCost > instance.budget ||
        result.operations != 511)
    {
        std::cerr << "Knapsack test FAILED\n";
        return 1;
    }

    // Caso adicional: presupuesto cero.
    instance.budget = 0;

    Solution empty = solveExact(instance);

    if (!empty.feasible ||
        empty.totalPower != 0 ||
        empty.totalCost != 0 ||
        !empty.selectedIndices.empty())
    {
        std::cerr << "Zero budget test FAILED\n";
        return 1;
    }

    std::cout << "Knapsack exact test: PASSED\n";

    return 0;
}
