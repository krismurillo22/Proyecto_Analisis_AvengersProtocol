
#include <iostream>
#include <stdexcept>

#include "knapsack.hpp"
#include "../common/timer.hpp"

using namespace avp::knapsack;
using namespace avp::common;

bool validateSolution(
    const Instance& instance,
    const Solution& solution)
{
    std::int64_t cost = 0;
    std::int64_t power = 0;

    std::vector<bool> seen(
        instance.heroes.size(), false
    );

    for (std::size_t index : solution.selectedIndices)
    {
        if (index >= instance.heroes.size()
            || seen[index])
        {
            return false;
        }

        seen[index] = true;

        cost += instance.heroes[index].cost;
        power += instance.heroes[index].power;
    }

    return solution.feasible
        && cost <= instance.budget
        && cost == solution.totalCost
        && power == solution.totalPower;
}

bool runTest(
    const std::string& name,
    const Instance& instance,
    std::int64_t expectedPower)
{
    Timer exactTimer;
    Solution exact = solveExact(instance);
    double exactTime = exactTimer.elapsedMs();

    Timer approxTimer;
    Solution approximate = solveApproximate(instance);
    double approxTime = approxTimer.elapsedMs();

    double quality = exact.totalPower > 0
        ? 100.0 * approximate.totalPower
          / exact.totalPower
        : 100.0;

    std::cout << "\n================================\n";
    std::cout << name << "\n";
    std::cout << "================================\n";

    std::cout << "Exact power: "
              << exact.totalPower << "\n";

    std::cout << "Approximate power: "
              << approximate.totalPower << "\n";

    std::cout << "Approximate cost: "
              << approximate.totalCost << "\n";

    std::cout << "Selected heroes:\n";

    for (std::size_t index :
         approximate.selectedIndices)
    {
        std::cout << " - "
                  << instance.heroes[index].name
                  << "\n";
    }

    std::cout << "Quality: "
              << quality << "%\n";

    std::cout << "Exact time: "
              << exactTime << " ms\n";

    std::cout << "Approximate time: "
              << approxTime << " ms\n";

    bool passed =
        validateSolution(instance, exact)
        && validateSolution(instance, approximate)
        && approximate.totalPower == expectedPower
        && approximate.totalPower <= exact.totalPower
        && 2 * approximate.totalPower >= exact.totalPower;

    std::cout << "Test: "
              << (passed ? "PASSED" : "FAILED")
              << "\n";

    return passed;
}

int main()
{
    Instance original{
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

    Instance bestSingleCase{
        {
            {"A", "Hero A", 1, 2},
            {"B", "Hero B", 100, 100}
        },
        100
    };

    Instance nonOptimalCase{
        {
            {"A", "Hero A", 10, 60},
            {"B", "Hero B", 20, 100},
            {"C", "Hero C", 30, 120}
        },
        50
    };

    Instance zeroBudget = original;
    zeroBudget.budget = 0;

    Instance emptyInstance{{}, 100};

    bool passed = true;

    passed &= runTest(
        "Original Avengers scenario",
        original, 409
    );

    passed &= runTest(
        "Best single hero scenario",
        bestSingleCase, 100
    );

    passed &= runTest(
        "Non-optimal approximation scenario",
        nonOptimalCase, 160
    );

    passed &= runTest(
        "Zero budget scenario",
        zeroBudget, 0
    );

    passed &= runTest(
        "Empty instance scenario",
        emptyInstance, 0
    );

    std::cout << "\n================================\n";
    std::cout << "MODIFIED GREEDY: "
              << (passed ? "ALL TESTS PASSED"
                         : "TESTS FAILED")
              << "\n";

    return passed ? 0 : 1;
}
