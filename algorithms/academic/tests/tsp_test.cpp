#include "tsp.hpp"

#include <algorithm>
#include <iostream>
#include <limits>
#include <random>
#include <set>
#include <stdexcept>

using namespace avp::tsp;

void check(bool condition, const std::string& description)
{
    if (!condition) throw std::runtime_error(description);
}

void checkTour(const std::vector<City>& cities, std::size_t start,
               const Solution& result, double optimum)
{
    const Route& route = result.route;
    check(route.size() == cities.size() + 1, "Wrong number of stops");
    check(route.front() == start && route.back() == start, "Wrong base");

    std::vector<bool> visited(cities.size());
    double length = 0.0;
    std::uint64_t expectedTours = 1;
    for (std::size_t i = 0; i < cities.size(); ++i)
    {
        const auto current = route[i];
        check(current < cities.size() && !visited[current], "Invalid visit");
        visited[current] = true;
        length += distance(cities[current], cities.at(route[i + 1]));
        if (i > 0) expectedTours *= i;
    }

    check(result.routesEvaluated == expectedTours, "Wrong permutation count");
    check(std::abs(length - result.totalDistance) < 1e-9, "Wrong length");
    check(std::abs(length - optimum) < 1e-9, "Wrong optimum");
}

void checkCase(const std::vector<City>& cities, std::size_t start, double optimum)
{
    const Instance instance(cities, cities.at(start).id);
    Trace trace;
    for (auto solver : {solveExact, solveIterative})
    {
        const auto result = solver(instance, nullptr);
        checkTour(cities, start, result, optimum);
        const auto traced = solver(instance, &trace);
        check(result.route == traced.route &&
              result.totalDistance == traced.totalDistance &&
              result.routesEvaluated == traced.routesEvaluated,
              "Trace changed the result");

        check(!trace.empty() && trace.size() <= 39, "Invalid trace length");
        check(trace.front().type == "start" && trace.front().route == Route{start},
              "Missing start event");
        check(trace.back().type == "finish" && trace.back().route == result.route &&
              trace.back().totalDistance == result.totalDistance &&
              trace.back().routesEvaluated == result.routesEvaluated,
              "Wrong finish event");

        std::set<Route> candidates;
        for (const auto& step : trace)
        {
            double length = 0.0;
            for (std::size_t i = 1; i < step.route.size(); ++i)
            {
                length += distance(cities.at(step.route[i - 1]), cities.at(step.route[i]));
            }
            check(std::abs(step.totalDistance - length) < 1e-9, "Wrong step length");
            if (step.type == "evaluate" || step.type == "new_best")
            {
                check(candidates.insert(step.route).second, "Repeated candidate");
            }
        }
        if (result.routesEvaluated <= 12)
        {
            check(candidates.size() == result.routesEvaluated, "Missing candidate");
        }
    }
}

// Independent reference: permute a list of destinations using the STL,
// computing distances directly from coordinates instead of the solver matrix.
double referenceOptimum(const std::vector<City>& cities, std::size_t start)
{
    Route order;
    for (std::size_t i = 0; i < cities.size(); ++i)
    {
        if (i != start) order.push_back(i);
    }

    double best = std::numeric_limits<double>::infinity();
    do
    {
        double length = 0.0;
        std::size_t previous = start;
        for (const auto next : order)
        {
            length += distance(cities[previous], cities[next]);
            previous = next;
        }
        best = std::min(best, length + distance(cities[previous], cities[start]));
    } while (std::next_permutation(order.begin(), order.end()));
    return best;
}

void checkRandomCases()
{
    std::mt19937 rng(2026);
    std::uniform_real_distribution<double> coordinate(-100.0, 100.0);
    for (std::size_t n = 2; n <= 8; ++n)
    {
        for (std::size_t repetition = 0; repetition < 10; ++repetition)
        {
            std::vector<City> cities;
            for (std::size_t i = 0; i < n; ++i)
            {
                cities.push_back({std::to_string(i), "City", coordinate(rng), coordinate(rng)});
            }
            const std::size_t start = repetition % n;
            checkCase(cities, start, referenceOptimum(cities, start));
        }
    }
}

void expectInvalid(const std::vector<City>& cities, const std::string& base)
{
    try
    {
        Instance instance(cities, base);
    }
    catch (const std::invalid_argument&)
    {
        return;
    }
    throw std::runtime_error("Invalid instance accepted");
}

int main()
{
    try
    {
        const City a{"A", "A", 0, 0};
        const City b{"B", "B", 3, 0};
        const City c{"C", "C", 3, 4};
        checkCase({a}, 0, 0);
        checkCase({a, c}, 1, 10);
        checkCase({a, b, c}, 0, 12);
        checkCase({a, b, {"C", "C", 0, 0}}, 1, 6);
        checkCase({a, {"B", "B", -1.5, 2}}, 0, 5);

        // The initial order crosses the square, so the first tour is suboptimal.
        const std::vector<City> square = {
            a, {"C", "C", 10, 10}, {"B", "B", 10, 0}, {"D", "D", 0, 10}
        };
        for (std::size_t start = 0; start < square.size(); ++start)
        {
            checkCase(square, start, 40);
        }

        expectInvalid({}, "A");
        expectInvalid({a, a}, "A");
        expectInvalid({a, b}, "X");
        expectInvalid({{" ", "A", 1, 2}}, " ");
        expectInvalid({{"A", "A", std::numeric_limits<double>::infinity(), 0}}, "A");
        expectInvalid({{"A", "A", 0, std::numeric_limits<double>::quiet_NaN()}}, "A");
        std::vector<City> tooMany;
        for (std::size_t i = 0; i <= maxCities; ++i)
        {
            tooMany.push_back({std::to_string(i), "City", 0, 0});
        }
        expectInvalid(tooMany, "0");

        tooMany.pop_back();
        checkCase(tooMany, 4, 0);
        checkRandomCases();
        std::cout << "TSP tours and input validation passed\n";
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
