
#include "generator.hpp"

#include <random>
#include <stdexcept>
#include <limits>
#include <cmath>

namespace avp::knapsack
{
    Instance generateInstance(
        std::size_t n,
        std::uint64_t seed,
        double budgetRatio)
    {
        if (!std::isfinite(budgetRatio) ||
            budgetRatio < 0.0 ||
            budgetRatio > 1.0)
        {
            throw std::invalid_argument(
                "Invalid budget ratio"
            );
        }

        if (n > static_cast<std::size_t>(
            std::numeric_limits<int>::max() / 100))
        {
            throw std::invalid_argument(
                "Instance size too large"
            );
        }

        std::mt19937_64 rng(seed);

        std::uniform_int_distribution<int>
            costDistribution(1, 100);

        std::uniform_int_distribution<int>
            powerDistribution(1, 200);

        Instance instance;
        instance.heroes.reserve(n);

        std::int64_t totalCost = 0;

        for (std::size_t i = 0; i < n; ++i)
        {
            Hero hero;

            hero.id = "H" + std::to_string(i + 1);
            hero.name = "Hero " + std::to_string(i + 1);

            hero.cost = costDistribution(rng);
            hero.power = powerDistribution(rng);

            totalCost += hero.cost;

            instance.heroes.push_back(hero);
        }

        instance.budget = static_cast<int>(
            totalCost * budgetRatio
        );

        return instance;
    }
}
