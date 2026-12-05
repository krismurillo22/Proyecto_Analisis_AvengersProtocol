
#pragma once

#include <cstdint>

namespace avp::common
{
    enum class Problem
    {
        Knapsack,
        TSP,
        SetCover
    };

    enum class Method
    {
        Exact,
        Approximate
    };

    struct ExecutionMetrics
    {
        double elapsedMs = 0.0;
        std::uint64_t operations = 0;
    };

    struct BenchmarkResult
    {
        Problem problem;
        Method method;

        std::uint64_t n = 0;
        std::uint64_t seed = 0;
        std::uint32_t repetition = 0;

        double elapsedMs = 0.0;
        double objectiveValue = 0.0;

        bool feasible = false;
    };
}
