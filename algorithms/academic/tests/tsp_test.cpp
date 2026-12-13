#include "tsp.hpp"

#include <iostream>
#include <limits>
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
    checkTour(cities, start, solveExact(instance), optimum);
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

        std::cout << "TSP tours and input validation passed\n";
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
