#include "tsp.hpp"

#include <utility>

namespace avp::tsp
{
    namespace
    {
        void enumerate(const Instance& instance, Route& route,
                       std::size_t position, Solution& best)
        {
            // The first and last entries are always the selected base.
            if (position == route.size() - 1)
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
                return;
            }

            for (std::size_t i = position; i < route.size() - 1; ++i)
            {
                std::swap(route[position], route[i]);
                enumerate(instance, route, position + 1, best);
                std::swap(route[position], route[i]);
            }
        }
    }

    Solution solveExact(const Instance& instance)
    {
        Route route = instance.initialRoute();
        Solution best;
        enumerate(instance, route, 1, best);
        return best;
    }
}
