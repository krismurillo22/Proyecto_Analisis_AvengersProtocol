
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <stdexcept>

#include "knapsack.hpp"
#include "generator.hpp"
#include "../../common/timer.hpp"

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

    for (std::size_t index :
         solution.selectedIndices)
    {
        if (index >= instance.heroes.size() ||
            seen[index])
        {
            return false;
        }

        seen[index] = true;

        cost += instance.heroes[index].cost;
        power += instance.heroes[index].power;
    }

    return solution.feasible &&
           cost == solution.totalCost &&
           power == solution.totalPower &&
           cost <= instance.budget;
}

using Solver = Solution (*)(const Instance&);

bool rejectsInvalid(
    Solver solver,
    const Instance& instance)
{
    try
    {
        solver(instance);
    }
    catch (const std::invalid_argument&)
    {
        return true;
    }

    return false;
}

int main()
{
    constexpr std::uint64_t totalTests = 10000;

    std::uint64_t passed = 0;
    std::uint64_t optimalMatches = 0;

    double minimumQuality = 100.0;
    double accumulatedQuality = 0.0;

    std::uint64_t worstSeed = 0;
    std::size_t worstN = 0;

    const double ratios[] = {
        0.10, 0.25, 0.50, 0.75, 0.90
    };

    Timer totalTimer;

    std::cout << "================================\n";
    std::cout << " K N A P S A C K - VALIDATION\n";
    std::cout << "================================\n";

    // Validate invalid inputs.
    const std::vector<Instance> invalidCases = {
        {{}, -1},
        {{{"A", "Hero A", 0, 10}}, 100},
        {{{"A", "Hero A", -5, 10}}, 100},
        {{{"A", "Hero A", 10, -5}}, 100}
    };

    for (const Instance& instance : invalidCases)
    {
        if (!rejectsInvalid(solveExact, instance) ||
            !rejectsInvalid(solveApproximate, instance))
        {
            std::cerr << "Invalid input test FAILED\n";
            return 1;
        }
    }

    std::cout << "Invalid input tests: PASSED\n";

    for (std::uint64_t test = 0;
         test < totalTests; ++test)
    {
        std::size_t n = 1 + test % 16;

        std::uint64_t seed = 2026 + test;

        double ratio = ratios[test % 5];

        Instance instance = generateInstance(
            n, seed, ratio
        );

        Solution exact = solveExact(instance);

        Solution approximate =
            solveApproximate(instance);

        std::uint64_t expectedOperations =
            (1ULL << (n + 1)) - 1;

        bool valid =
            validateSolution(instance, exact) &&
            validateSolution(instance, approximate) &&
            approximate.totalPower <= exact.totalPower &&
            2 * approximate.totalPower >= exact.totalPower &&
            exact.operations == expectedOperations;

        if (!valid)
        {
            std::cerr << "\nVALIDATION FAILED\n";
            std::cerr << "Test: " << test << "\n";
            std::cerr << "Seed: " << seed << "\n";
            std::cerr << "N: " << n << "\n";
            std::cerr << "Ratio: " << ratio << "\n";

            return 1;
        }

        double quality = exact.totalPower > 0
            ? 100.0 * approximate.totalPower
              / exact.totalPower
            : 100.0;

        accumulatedQuality += quality;

        if (quality < minimumQuality)
        {
            minimumQuality = quality;
            worstSeed = seed;
            worstN = n;
        }

        if (approximate.totalPower ==
            exact.totalPower)
        {
            ++optimalMatches;
        }

        ++passed;

        if (passed % 1000 == 0)
        {
            std::cout << "Progress: "
                      << passed << "/"
                      << totalTests << "\n";
        }
    }

    double elapsed = totalTimer.elapsedMs();

    std::cout << std::fixed
              << std::setprecision(4);

    std::cout << "\n================================\n";
    std::cout << " VALIDATION RESULTS\n";
    std::cout << "================================\n";

    std::cout << "Tests executed: "
              << totalTests << "\n";

    std::cout << "Tests passed: "
              << passed << "\n";

    std::cout << "Optimal matches: "
              << optimalMatches << "\n";

    std::cout << "Optimal match rate: "
              << 100.0 * optimalMatches / totalTests
              << "%\n";

    std::cout << "Average quality: "
              << accumulatedQuality / totalTests
              << "%\n";

    std::cout << "Minimum quality: "
              << minimumQuality << "%\n";

    if (worstN != 0)
    {
        std::cout << "Worst instance seed: "
                  << worstSeed << "\n";

        std::cout << "Worst instance size: "
                  << worstN << "\n";
    }

    std::cout << "Total validation time: "
              << elapsed << " ms\n";

    std::cout << "Approximation guarantee: PASSED\n";
    std::cout << "ALL VALIDATIONS PASSED\n";

    return 0;
}
