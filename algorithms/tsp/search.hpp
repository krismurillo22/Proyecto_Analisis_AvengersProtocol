#pragma once

#include "tsp.hpp"

#include <utility>

namespace avp::tsp
{
    // Both enumerators score complete tours against the same distance matrix.
    class Search
    {
    public:
        explicit Search(const Instance& input)
            : route(input.initialRoute()), instance(input)
        {
        }

        Route route;

        void evaluate()
        {
            double length = 0.0;
            for (std::size_t i = 1; i < route.size(); ++i)
            {
                length += instance.leg(route[i - 1], route[i]);
            }

            ++best.routesEvaluated;
            if (best.routesEvaluated == 1 || length < best.totalDistance)
            {
                best.totalDistance = length;
                best.route = route;
            }
        }

        Solution finish()
        {
            return std::move(best);
        }

    private:
        const Instance& instance;
        Solution best;
    };
}
