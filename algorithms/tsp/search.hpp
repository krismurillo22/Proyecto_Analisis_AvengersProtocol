#pragma once

#include "tsp.hpp"

#include <utility>

namespace avp::tsp
{
    // Both enumerators score complete tours against the same distance matrix.
    class Search
    {
    public:
        Search(const Instance& input, Trace* events)
            : route(input.initialRoute()), instance(input), trace(events)
        {
            if (!trace) return;

            std::uint64_t count = 1;
            for (std::size_t i = 2; i < route.size() - 1; ++i)
            {
                count *= i;
            }
            sampleInterval = (count + 11) / 12;
            trace->clear();
            trace->push_back({"start", "Rutas por evaluar · " + std::to_string(count),
                              {route.front()}, 0.0, 0});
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
            const bool improved = best.routesEvaluated == 1 || length < best.totalDistance;
            if (improved)
            {
                best.totalDistance = length;
                best.route = route;
            }

            if (trace) recordCandidate(length, improved);
        }

        Solution finish()
        {
            if (trace)
            {
                Route prefix{best.route.front()};
                double length = 0.0;
                for (std::size_t i = 1; i + 1 < best.route.size(); ++i)
                {
                    length += instance.leg(prefix.back(), best.route[i]);
                    prefix.push_back(best.route[i]);
                    trace->push_back({"visit", "Recorriendo la ruta óptima",
                                      prefix, length, best.routesEvaluated});
                }
                trace->push_back({"finish", "Regreso a la base",
                                  best.route, best.totalDistance, best.routesEvaluated});
            }
            return std::move(best);
        }

    private:
        void recordCandidate(double length, bool improved)
        {
            // Keep the first routes, regular samples and up to 12 extra improvements.
            const auto count = best.routesEvaluated;
            if (count > 4 && count % sampleInterval != 0)
            {
                if (!improved || extraImprovements == 12) return;
                ++extraImprovements;
            }
            trace->push_back({
                improved ? "new_best" : "evaluate",
                improved ? "Nueva mejor ruta" : "Evaluando ruta",
                route, length, count
            });
        }

        const Instance& instance;
        Trace* trace;
        Solution best;
        std::uint64_t sampleInterval = 1;
        std::size_t extraImprovements = 0;
    };
}
