#include "knapsack.hpp"
#include <algorithm>
#include <stdexcept>

namespace avp::knapsack {
    namespace {
        Solution solve(const Instance& instance, Trace* trace) {
            const auto n = instance.heroes.size();

            if (instance.budget < 0 || n > 24)
                throw std::invalid_argument("Invalid budget or size limit exceeded");

            for (const auto& hero : instance.heroes)
                if (hero.cost <= 0 || hero.power < 0)
                    throw std::invalid_argument("Invalid hero cost or power");

            Solution best;
            best.feasible = true;
            std::vector<std::size_t> selection;
            selection.reserve(n);
            const std::uint64_t count = 1ULL << n;
            const auto interval = std::max<std::uint64_t>(1, count / 16);

            if (trace) {
                trace->clear();
                trace->push_back({"start", "Enumeracion binaria de " + std::to_string(count) + " subconjuntos", {}, 0, 0, 0, -1});
            }

            for (std::uint64_t mask = 0; mask < count; ++mask) {
                selection.clear();
                std::int64_t cost = 0, power = 0;
                for (std::size_t i = 0; i < n; ++i) {
                    ++best.operations;
                    if (mask & (1ULL << i)) {
                        selection.push_back(i);
                        cost += instance.heroes[i].cost;
                        power += instance.heroes[i].power;
                    }
                }

                const bool feasible = cost <= instance.budget;
                if (trace && (mask < 8 || (mask + 1) % interval == 0))
                    trace->push_back({
                            feasible ? "evaluate" : "reject", 
                            "Mascara " + std::to_string(mask) + (feasible ? ": presupuesto valido" : ": presupuesto excedido"), 
                            selection, cost, power, best.operations, -1
                        }
                    );

                if (feasible && power > best.totalPower) {
                    best.totalCost = cost;
                    best.totalPower = power;
                    best.selectedIndices = selection;
                    if (trace) 
                        trace->push_back({"new_best", 
                            "Nueva mejor solucion: " + std::to_string(power) + " puntos", 
                            selection, cost, power, best.operations, -1
                        });
                }
            }

            if (trace) 
                trace->push_back({"finish", "Solucion optima. " + std::to_string(count) + " subconjuntos evaluados", 
                    best.selectedIndices, best.totalCost, best.totalPower, best.operations, -1
                });

            return best;
        }
    }

    Solution solveIterative(const Instance& instance) { 
        return solve(instance, nullptr); 
    }

    Solution solveIterativeTraced(const Instance& instance, Trace& trace) { 
        return solve(instance, &trace); 
    }
}
