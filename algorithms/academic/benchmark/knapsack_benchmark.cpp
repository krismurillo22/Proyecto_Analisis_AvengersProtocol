
#include <iostream>
#include <fstream>
#include <iomanip>
#include <filesystem>
#include <vector>
#include <string>
#include <stdexcept>
#include <locale>

#include "knapsack.hpp"
#include "generator.hpp"
#include "../../common/timer.hpp"

using namespace avp::knapsack;
using namespace avp::common;

using Solver = Solution (*)(const Instance&);

struct Measurement
{
    Solution solution;
    double elapsedMs;
};

Measurement measure(
    Solver solver,
    const Instance& instance)
{
    Timer timer;

    Solution solution = solver(instance);

    double elapsedMs = timer.elapsedMs();

    return {std::move(solution), elapsedMs};
}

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

void writeHeader(std::ofstream& file)
{
    file << "problem,experiment,method,n,"
         << "repetition,seed,budget_ratio,budget,"
         << "elapsed_ms,objective_value,total_cost,"
         << "selected_count,operations,feasible,"
         << "optimal_value,quality_percent,"
         << "gap_percent\n";
}

void writeResult(
    std::ofstream& file,
    const std::string& experiment,
    const std::string& method,
    const Instance& instance,
    std::size_t n,
    int repetition,
    std::uint64_t seed,
    double budgetRatio,
    const Measurement& measurement,
    bool optimalKnown,
    std::int64_t optimalValue)
{
    const Solution& result =
        measurement.solution;

    file << "knapsack" << ","
         << experiment << ","
         << method << ","
         << n << ","
         << repetition << ","
         << seed << ","
         << budgetRatio << ","
         << instance.budget << ","
         << measurement.elapsedMs << ","
         << result.totalPower << ","
         << result.totalCost << ","
         << result.selectedIndices.size() << ","
         << result.operations << ","
         << (result.feasible ? 1 : 0) << ",";

    if (optimalKnown)
    {
        double quality = optimalValue > 0
            ? 100.0 * result.totalPower
              / optimalValue
            : 100.0;

        double gap = 100.0 - quality;

        file << optimalValue << ","
             << quality << ","
             << gap;
    }
    else
    {
        // Optimal value and quality unknown.
        file << ",,";
    }

    file << "\n";
    file.flush();

    if (!file)
    {
        throw std::runtime_error(
            "CSV write failed"
        );
    }
}

void runComparison(
    std::ofstream& file,
    const std::vector<std::size_t>& sizes,
    int repetitions)
{
    constexpr double budgetRatio = 0.5;

    std::cout << "\nEXPERIMENT A: COMPARISON\n";

    for (std::size_t n : sizes)
    {
        for (int rep = 1;
             rep <= repetitions; ++rep)
        {
            std::uint64_t seed =
                2026ULL + n * 1000ULL + rep;

            Instance instance =
                generateInstance(
                    n, seed, budgetRatio
                );

            Measurement exact;
            Measurement approximate;

            // Alternate execution order.
            if (rep % 2 == 0)
            {
                approximate = measure(
                    solveApproximate, instance
                );

                exact = measure(
                    solveExact, instance
                );
            }
            else
            {
                exact = measure(
                    solveExact, instance
                );

                approximate = measure(
                    solveApproximate, instance
                );
            }

            if (!validateSolution(
                    instance, exact.solution) ||
                !validateSolution(
                    instance, approximate.solution) ||
                approximate.solution.totalPower >
                    exact.solution.totalPower ||
                2 * approximate.solution.totalPower <
                    exact.solution.totalPower)
            {
                throw std::runtime_error(
                    "Comparison validation failed"
                );
            }

            writeResult(
                file, "comparison", "exact",
                instance, n, rep, seed,
                budgetRatio, exact, true,
                exact.solution.totalPower
            );

            writeResult(
                file, "comparison", "approximate",
                instance, n, rep, seed,
                budgetRatio, approximate, true,
                exact.solution.totalPower
            );

            std::cout
                << "N=" << n
                << " | Rep=" << rep
                << " | Exact="
                << exact.elapsedMs << " ms"
                << " | Approx="
                << approximate.elapsedMs << " ms"
                << "\n";
        }
    }
}

void runScalability(
    std::ofstream& file,
    const std::vector<std::size_t>& sizes,
    int repetitions)
{
    constexpr double budgetRatio = 0.5;

    std::cout << "\nEXPERIMENT B: SCALABILITY\n";

    for (std::size_t n : sizes)
    {
        for (int rep = 1;
             rep <= repetitions; ++rep)
        {
            std::uint64_t seed =
                2026ULL + n * 1000ULL + rep;

            Instance instance =
                generateInstance(
                    n, seed, budgetRatio
                );

            Measurement approximate = measure(
                solveApproximate, instance
            );

            if (!validateSolution(
                instance, approximate.solution))
            {
                throw std::runtime_error(
                    "Scalability validation failed"
                );
            }

            writeResult(
                file, "scalability", "approximate",
                instance, n, rep, seed,
                budgetRatio, approximate,
                false, 0
            );

            std::cout
                << "N=" << n
                << " | Rep=" << rep
                << " | Approx="
                << approximate.elapsedMs
                << " ms\n";
        }
    }
}

int main(int argc, char* argv[])
{
    try
    {
        std::string mode =
            argc > 1 ? argv[1] : "quick";

        if (mode != "quick" &&
            mode != "comparison" &&
            mode != "scalability" &&
            mode != "all")
        {
            std::cerr
                << "Usage: knapsack_benchmark "
                << "[quick|comparison|scalability|all]\n";

            return 1;
        }

        std::filesystem::create_directories(
            "algorithms/academic/results"
        );

        std::string output =
            "algorithms/academic/results/knapsack_"
            + mode + ".csv";

        std::ofstream file(output);

        if (!file.is_open())
        {
            throw std::runtime_error(
                "Cannot open CSV file"
            );
        }

        file.imbue(std::locale::classic());

        file << std::fixed
             << std::setprecision(9);

        std::cout << std::fixed
                  << std::setprecision(6);

        writeHeader(file);

        std::cout << "================================\n";
        std::cout << " AVENGERS PROTOCOL - BENCHMARK\n";
        std::cout << "================================\n";
        std::cout << "Mode: " << mode << "\n";

        // Warm-up outside recorded measurements.
        Instance warmup =
            generateInstance(12, 42, 0.5);

        solveExact(warmup);
        solveApproximate(warmup);

        Timer totalTimer;

        const std::vector<std::size_t>
            comparisonSizes = {
                8, 10, 12, 15, 18,
                20, 22, 24, 26, 28
            };

        const std::vector<std::size_t>
            scalabilitySizes = {
                100, 500, 1000, 5000,
                10000, 50000, 100000,
                500000, 1000000
            };

        if (mode == "quick")
        {
            runComparison(
                file, {8, 12, 16, 20}, 3
            );

            runScalability(
                file, {100, 1000, 10000}, 3
            );
        }

        if (mode == "comparison" ||
            mode == "all")
        {
            runComparison(
                file, comparisonSizes, 10
            );
        }

        if (mode == "scalability" ||
            mode == "all")
        {
            runScalability(
                file, scalabilitySizes, 10
            );
        }

        file.close();

        std::cout << "\n================================\n";
        std::cout << "BENCHMARK COMPLETED\n";
        std::cout << "CSV: " << output << "\n";
        std::cout << "Total time: "
                  << totalTimer.elapsedMs()
                  << " ms\n";

        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "ERROR: "
                  << error.what() << "\n";

        return 1;
    }
}
