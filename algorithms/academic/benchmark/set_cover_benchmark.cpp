#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>

#include "set_cover.hpp"
#include "../../common/timer.hpp"

using namespace avp::set_cover;
using avp::common::Timer;

constexpr int SKILLS = 12;
constexpr int REPETITIONS = 5;

// Reproducible instance. Always feasible: every skill
// is given to at least one hero.
Instance generateInstance(int n, std::uint64_t seed)
{
    std::mt19937_64 rng(seed);
    Instance instance;

    for (int h = 1; h <= n; ++h)
    {
        const std::string number = std::to_string(h);

        instance.heroes.push_back(
            {"H" + number, "Hero " + number, {}}
        );
    }

    for (int s = 1; s <= SKILLS; ++s)
    {
        const std::string skill = "S" + std::to_string(s);
        const std::size_t owner = rng() % n;

        instance.required.push_back(skill);

        for (std::size_t h = 0;
             h < instance.heroes.size(); ++h)
        {
            // Other heroes have a 25% chance of having it.
            const bool lucky = rng() % 4 == 0;

            if (h == owner || lucky)
            {
                instance.heroes[h].skills.push_back(skill);
            }
        }
    }

    return instance;
}

int main()
{
    const std::string output =
        "algorithms/academic/results/set_cover_comparison.csv";

    std::filesystem::create_directories(
        "algorithms/academic/results"
    );

    std::ofstream file(output);

    if (!file)
    {
        std::cerr << "ERROR: Cannot open CSV file\n";
        return 1;
    }

    file << std::fixed << std::setprecision(6)
         << "problem,size,skills,seed,repetition,"
         << "method,time_ms,objective\n";

    // Warm-up outside recorded measurements.
    const Instance warmup = generateInstance(10, 42);
    solveExact(warmup);
    solveApproximate(warmup);

    for (int n : {5, 8, 10, 12, 15, 18, 20})
    {
        for (int rep = 1; rep <= REPETITIONS; ++rep)
        {
            const std::uint64_t seed = 2026 + n * 1000 + rep;
            const Instance instance = generateInstance(n, seed);

            Timer timer;
            const Solution exact = solveExact(instance);
            const double exactMs = timer.elapsedMs();

            timer.reset();
            const Solution greedy = solveApproximate(instance);
            const double greedyMs = timer.elapsedMs();

            if (!exact.feasible || !greedy.feasible ||
                greedy.selectedIndices.size() <
                    exact.selectedIndices.size())
            {
                std::cerr << "ERROR: Invalid solution\n";
                return 1;
            }

            auto write = [&](
                const char* method,
                double elapsedMs,
                const Solution& solution)
            {
                file << "set-cover," << n << "," << SKILLS
                     << "," << seed << "," << rep << ","
                     << method << "," << elapsedMs << ","
                     << solution.selectedIndices.size() << "\n";
            };

            write("exact", exactMs, exact);
            write("approximate", greedyMs, greedy);

            std::cout
                << "N=" << n << " | Rep=" << rep
                << " | Exact=" << exactMs << " ms ("
                << exact.selectedIndices.size() << ")"
                << " | Greedy=" << greedyMs << " ms ("
                << greedy.selectedIndices.size() << ")\n";
        }
    }

    std::cout << "CSV: " << output << "\n";

    return 0;
}
