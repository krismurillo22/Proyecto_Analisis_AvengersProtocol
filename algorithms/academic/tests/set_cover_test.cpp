#include <algorithm>
#include <iostream>
#include <random>
#include <set>
#include <string>

#include "set_cover.hpp"

using namespace avp::set_cover;

bool validCover(
    const Instance& instance,
    const Solution& solution)
{
    std::set<std::string> covered;
    std::set<std::size_t> used;

    for (std::size_t index : solution.selectedIndices)
    {
        if (index >= instance.heroes.size() ||
            !used.insert(index).second)
        {
            return false;
        }

        const auto& skills = instance.heroes[index].skills;
        covered.insert(skills.begin(), skills.end());
    }

    for (const std::string& skill : instance.required)
    {
        if (!covered.count(skill)) return false;
    }

    return true;
}

bool runTest(
    const std::string& name,
    const Instance& instance,
    bool feasible,
    std::size_t expectedExact,
    std::size_t expectedGreedy)
{
    const Solution exact = solveExact(instance);
    const Solution greedy = solveApproximate(instance);
    const Solution own = solveRarestFirst(instance);

    const bool passed =
        exact.feasible == feasible &&
        greedy.feasible == feasible &&
        own.feasible == feasible &&
        own.selectedIndices.size() >= expectedExact &&
        exact.selectedIndices.size() == expectedExact &&
        greedy.selectedIndices.size() == expectedGreedy &&
        (!feasible ||
            (validCover(instance, exact) &&
             validCover(instance, greedy) &&
             validCover(instance, own)));

    std::cout << name
              << " | Exact=" << exact.selectedIndices.size()
              << " | Greedy=" << greedy.selectedIndices.size()
              << " | Own=" << own.selectedIndices.size()
              << " | " << (passed ? "PASSED" : "FAILED")
              << "\n";

    return passed;
}

// Smallest cover by bitmask, independent from solveExact.
// Returns -1 when no team covers everything.
int referenceOptimum(const Instance& instance)
{
    const std::size_t n = instance.heroes.size();
    int best = -1;

    for (unsigned mask = 0; mask < (1u << n); ++mask)
    {
        Solution candidate;

        for (std::size_t i = 0; i < n; ++i)
        {
            if (mask & (1u << i))
            {
                candidate.selectedIndices.push_back(i);
            }
        }

        const int size = static_cast<int>(
            candidate.selectedIndices.size()
        );

        if ((best < 0 || size < best) &&
            validCover(instance, candidate))
        {
            best = size;
        }
    }

    return best;
}

// Random instances: optimality and the H(s) guarantee.
bool runRandomTests()
{
    std::mt19937_64 rng(2026);

    int solvable = 0;
    int greedyOptimal = 0;
    int ownOptimal = 0;

    for (int test = 0; test < 500; ++test)
    {
        Instance instance;

        const int n = 1 + static_cast<int>(rng() % 8);
        const int m = 1 + static_cast<int>(rng() % 8);

        for (int s = 0; s < m; ++s)
        {
            instance.required.push_back(
                "S" + std::to_string(s)
            );
        }

        std::size_t largest = 0;

        for (int h = 0; h < n; ++h)
        {
            Hero hero{"H" + std::to_string(h), "Hero", {}};

            for (const std::string& skill : instance.required)
            {
                if (rng() % 3 == 0) hero.skills.push_back(skill);
            }

            largest = std::max(largest, hero.skills.size());
            instance.heroes.push_back(hero);
        }

        const int optimum = referenceOptimum(instance);
        const Solution exact = solveExact(instance);
        const Solution greedy = solveApproximate(instance);
        const Solution own = solveRarestFirst(instance);

        if (exact.feasible != (optimum >= 0) ||
            greedy.feasible != (optimum >= 0) ||
            own.feasible != (optimum >= 0))
        {
            return false;
        }

        if (optimum < 0) continue;

        double harmonic = 0.0;

        for (std::size_t i = 1; i <= largest; ++i)
        {
            harmonic += 1.0 / static_cast<double>(i);
        }

        if (static_cast<int>(exact.selectedIndices.size())
                != optimum ||
            !validCover(instance, exact) ||
            !validCover(instance, greedy) ||
            !validCover(instance, own) ||
            static_cast<int>(own.selectedIndices.size()) < optimum ||
            static_cast<double>(greedy.selectedIndices.size()) >
                harmonic * optimum + 1e-9)
        {
            return false;
        }

        ++solvable;

        if (static_cast<int>(greedy.selectedIndices.size()) == optimum)
            ++greedyOptimal;

        if (static_cast<int>(own.selectedIndices.size()) == optimum)
            ++ownOptimal;
    }

    std::cout << "Random cases with a cover: " << solvable
              << " | Greedy optimal: " << greedyOptimal
              << " | Own optimal: " << ownOptimal << "\n";

    return true;
}

int main()
{
    const std::vector<std::string> letters =
        {"A", "B", "C", "D", "E", "F"};

    const std::vector<Hero> heroes = {
        {"H1", "Hero 1", {"A", "B", "C", "D"}},
        {"H2", "Hero 2", {"A", "B", "E"}},
        {"H3", "Hero 3", {"C", "D", "F"}}
    };

    const std::vector<Hero> repeated = {
        {"H1", "Hero 1", {"A", "A", "B"}}
    };

    bool passed = true;

    passed &= runTest(
        "Greedy is not optimal",
        Instance{heroes, letters}, true, 2, 3
    );

    passed &= runTest(
        "Empty universe",
        Instance{heroes, {}}, true, 0, 0
    );

    passed &= runTest(
        "Impossible cover",
        Instance{heroes, {"A", "Z"}}, false, 0, 0
    );

    passed &= runTest(
        "No heroes",
        Instance{{}, {"A"}}, false, 0, 0
    );

    passed &= runTest(
        "Repeated skills",
        Instance{repeated, {"A", "B", "A"}}, true, 1, 1
    );

    const bool random = runRandomTests();

    std::cout << "500 random instances | "
              << (random ? "PASSED" : "FAILED") << "\n";

    passed &= random;

    std::cout << "SET COVER: "
              << (passed ? "ALL TESTS PASSED" : "TESTS FAILED")
              << "\n";

    return passed ? 0 : 1;
}
