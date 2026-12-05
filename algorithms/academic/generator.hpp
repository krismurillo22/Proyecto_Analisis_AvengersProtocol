
#pragma once

#include "knapsack.hpp"

namespace avp::knapsack
{
    Instance generateInstance(
        std::size_t n,
        std::uint64_t seed,
        double budgetRatio = 0.5
    );
}
