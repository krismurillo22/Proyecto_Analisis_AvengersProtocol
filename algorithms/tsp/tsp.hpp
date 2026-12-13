#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace avp::tsp
{
    inline constexpr std::size_t maxCities = 10;

    struct City
    {
        std::string id;
        std::string name;
        double x = 0.0;
        double y = 0.0;
    };

    inline double distance(const City& from, const City& to)
    {
        const double dx = to.x - from.x;
        const double dy = to.y - from.y;
        return std::hypot(dx, dy);
    }

    using Route = std::vector<std::size_t>;

    class Instance
    {
    public:
        Instance(const std::vector<City>& cities, const std::string& startId);

        const Route& initialRoute() const { return route; }

        double leg(std::size_t from, std::size_t to) const
        {
            return distances[from][to];
        }

    private:
        Route route;
        std::vector<std::vector<double>> distances;
    };

    struct Solution
    {
        Route route;
        double totalDistance = 0.0;
        std::uint64_t routesEvaluated = 0;
    };

    struct TraceEvent
    {
        std::string type;
        std::string message;
        Route route;
        double totalDistance;
        std::uint64_t routesEvaluated;
    };

    using Trace = std::vector<TraceEvent>;

    Solution solveExact(const Instance& instance, Trace* trace = nullptr);
    Solution solveIterative(const Instance& instance, Trace* trace = nullptr);
}
