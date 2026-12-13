#include "tsp.hpp"
#include "../../common/timer.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>

using namespace avp::tsp;
using avp::common::Timer;

constexpr int repetitions = 10;

Instance generateInstance(std::size_t size, std::uint32_t seed)
{
    std::mt19937 random(seed);
    std::uniform_int_distribution<int> x(15, 785);
    std::uniform_int_distribution<int> y(15, 385);
    std::vector<City> cities;
    for (std::size_t i = 0; i < size; ++i)
    {
        const auto id = std::to_string(i);
        cities.push_back({id, "City " + id, double(x(random)), double(y(random))});
    }
    return Instance(cities, "0");
}

struct Measurement
{
    Solution result;
    double timeMs;
};

using Solver = Solution (*)(const Instance&, Trace*);

Measurement measure(Solver solver, const Instance& instance, std::uint64_t runs)
{
    Solution result;
    Timer timer;
    for (std::uint64_t i = 0; i < runs; ++i)
    {
        result = solver(instance, nullptr);
    }
    const double timeMs = timer.elapsedMs() / runs;
    return {std::move(result), timeMs};
}

void validate(const Instance& instance, const Solution& result, std::uint64_t tours)
{
    const auto& initial = instance.initialRoute();
    const auto& route = result.route;
    if (result.routesEvaluated != tours || route.size() != initial.size() ||
        route.front() != initial.front() || route.back() != initial.back() ||
        !std::is_permutation(route.begin(), route.end(), initial.begin()))
    {
        throw std::runtime_error("Invalid TSP tour");
    }

    double total = 0.0;
    for (std::size_t i = 1; i < route.size(); ++i)
    {
        total += instance.leg(route[i - 1], route[i]);
    }
    if (std::abs(total - result.totalDistance) > 1e-9)
    {
        throw std::runtime_error("Incorrect TSP distance");
    }
}

void printStats(std::size_t size, const char* method, const std::vector<double>& samples)
{
    const auto [minimum, maximum] = std::minmax_element(samples.begin(), samples.end());
    const double mean = std::accumulate(samples.begin(), samples.end(), 0.0) / samples.size();
    std::cout << size << ',' << method << ',' << *minimum << ',' << mean << ',' << *maximum << '\n';
}

int main()
{
    try
    {
        std::ostringstream csv;
        csv << std::fixed << std::setprecision(9)
            << "problem,size,skills,seed,repetition,method,time_ms,objective,routes,runs\n";
        std::cout << std::fixed << std::setprecision(9)
                  << "size,method,min_ms,mean_ms,max_ms\n";

        const auto warmup = generateInstance(8, 42);
        solveExact(warmup);
        solveIterative(warmup);

        std::uint64_t tours = 1;
        for (std::size_t size = 2; size <= maxCities; ++size)
        {
            tours *= size - 1;
            if (size < 4) continue;

            // Average a batch on tiny maps to reduce clock quantization.
            const auto runs = std::max<std::uint64_t>(1, 20000 / tours);
            std::vector<double> recursiveTimes;
            std::vector<double> iterativeTimes;

            for (int rep = 1; rep <= repetitions; ++rep)
            {
                const std::uint32_t seed = 2026 + size * 1000 + rep;
                const auto instance = generateInstance(size, seed);
                Measurement recursive;
                Measurement iterative;
                if (rep % 2 == 1)
                {
                    recursive = measure(solveExact, instance, runs);
                    iterative = measure(solveIterative, instance, runs);
                }
                else
                {
                    iterative = measure(solveIterative, instance, runs);
                    recursive = measure(solveExact, instance, runs);
                }

                validate(instance, recursive.result, tours);
                validate(instance, iterative.result, tours);
                if (std::abs(recursive.result.totalDistance - iterative.result.totalDistance) > 1e-9)
                {
                    throw std::runtime_error("TSP methods disagree");
                }

                const auto write = [&](const char* method, const Measurement& measurement) {
                    csv << "tsp," << size << ",0," << seed << ',' << rep << ',' << method
                        << ',' << measurement.timeMs << ',' << measurement.result.totalDistance
                        << ',' << tours << ',' << runs << '\n';
                };
                write("exact", recursive);
                write("iterative", iterative);
                recursiveTimes.push_back(recursive.timeMs);
                iterativeTimes.push_back(iterative.timeMs);
            }

            printStats(size, "exact", recursiveTimes);
            printStats(size, "iterative", iterativeTimes);
        }

        const std::filesystem::path directory = "algorithms/academic/results";
        std::filesystem::create_directories(directory);
        std::ofstream file;
        file.exceptions(std::ios::failbit | std::ios::badbit);
        file.open(directory / "tsp_comparison.csv");
        file << csv.str();
        file.close();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
