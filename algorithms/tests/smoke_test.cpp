
#include <iostream>
#include <thread>
#include <chrono>

#include "../common/types.hpp"
#include "../common/timer.hpp"

int main()
{
    using namespace avp::common;

    Timer timer;

    std::this_thread::sleep_for(
        std::chrono::milliseconds(10)
    );

    ExecutionMetrics metrics;

    metrics.elapsedMs = timer.elapsedMs();

    std::cout << "================================\n";
    std::cout << "   AVENGERS PROTOCOL ENGINE\n";
    std::cout << "================================\n";

    std::cout << "C++ Engine: ONLINE\n";
    std::cout << "Common Types: ONLINE\n";
    std::cout << "Timer: ONLINE\n";

    std::cout << "Timer test: "
              << metrics.elapsedMs
              << " ms\n";

    std::cout << "Knapsack: Pending\n";
    std::cout << "TSP: Pending\n";
    std::cout << "Set Cover: Pending\n";
    std::cout << "================================\n";

    if (metrics.elapsedMs <= 0.0)
    {
        std::cerr << "Timer validation failed.\n";
        return 1;
    }

    std::cout << "Timer validation: PASSED\n";
    return 0;
}
