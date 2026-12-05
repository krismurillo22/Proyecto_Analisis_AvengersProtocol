
#pragma once

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

namespace avp::knapsack
{
    struct Hero
    {
        std::string id;
        std::string name;

        int cost;
        int power;
    };

    struct Instance
    {
        std::vector<Hero> heroes;
        int budget;
    };

    struct Solution
    {
        std::vector<std::size_t> selectedIndices;

        std::int64_t totalCost = 0;
        std::int64_t totalPower = 0;

        std::uint64_t operations = 0;
        bool feasible = false;
    };

    Solution solveExact(const Instance& instance);
    Solution solveApproximate(const Instance& instance);
}
