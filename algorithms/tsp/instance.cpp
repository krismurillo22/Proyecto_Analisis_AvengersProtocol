#include "tsp.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <unordered_set>

namespace avp::tsp
{
    Instance::Instance(const std::vector<City>& cities, const std::string& startId)
    {
        const std::size_t n = cities.size();
        if (n == 0 || n > maxCities)
        {
            throw std::invalid_argument("Invalid number of cities");
        }

        const auto base = std::find_if(cities.begin(), cities.end(),
            [&](const City& city) { return city.id == startId; });
        if (base == cities.end())
        {
            throw std::invalid_argument("Unknown start city");
        }

        route.reserve(n + 1);
        route.push_back(base - cities.begin());

        std::unordered_set<std::string> ids;
        for (std::size_t i = 0; i < n; ++i)
        {
            const City& city = cities[i];
            if (city.id.find_first_not_of(" \r\n\t") == std::string::npos ||
                !ids.insert(city.id).second)
            {
                throw std::invalid_argument("Invalid or duplicate city ID");
            }

            if (!std::isfinite(city.x) || !std::isfinite(city.y))
            {
                throw std::invalid_argument("Invalid city coordinates");
            }

            if (i != route.front())
            {
                route.push_back(i);
            }
        }
        route.push_back(route.front());

        distances.assign(n, std::vector<double>(n));
        for (std::size_t i = 0; i < n; ++i)
        {
            for (std::size_t j = i + 1; j < n; ++j)
            {
                const double length = distance(cities[i], cities[j]);
                if (length > std::numeric_limits<double>::max() / (2 * n))
                {
                    throw std::invalid_argument("City distance too large");
                }

                distances[i][j] = length;
                distances[j][i] = length;
            }
        }
    }
}
