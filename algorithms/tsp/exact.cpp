#include "search.hpp"

#include <utility>

namespace avp::tsp
{
    namespace
    {
        void enumerate(Search& search, std::size_t position)
        {
            // The first and last entries are always the selected base.
            Route& route = search.route;
            if (position == route.size() - 1)
            {
                search.evaluate();
                return;
            }

            for (std::size_t i = position; i < route.size() - 1; ++i)
            {
                std::swap(route[position], route[i]);
                enumerate(search, position + 1);
                std::swap(route[position], route[i]);
            }
        }
    }

    Solution solveExact(const Instance& instance, Trace* trace)
    {
        Search search(instance, trace);
        enumerate(search, 1);
        return search.finish();
    }
}
