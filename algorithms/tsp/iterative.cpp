#include "search.hpp"

#include <algorithm>

namespace avp::tsp
{
    namespace
    {
        bool nextTour(Route& route)
        {
            // Leave both copies of the base in place. Find the descending suffix.
            const std::size_t last = route.size() - 2;
            std::size_t suffix = last;
            while (suffix > 1 && route[suffix - 1] > route[suffix])
            {
                --suffix;
            }
            if (suffix <= 1) return false;

            // Increase the pivot as little as possible, then reset the suffix.
            const std::size_t pivot = suffix - 1;
            std::size_t successor = last;
            while (route[successor] < route[pivot])
            {
                --successor;
            }

            std::swap(route[pivot], route[successor]);
            std::reverse(route.begin() + suffix, route.end() - 1);
            return true;
        }
    }

    Solution solveIterative(const Instance& instance, Trace* trace)
    {
        Search search(instance, trace);
        do
        {
            search.evaluate();
        } while (nextTour(search.route));

        return search.finish();
    }
}
