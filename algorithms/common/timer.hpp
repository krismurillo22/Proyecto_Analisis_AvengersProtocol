
#pragma once

#include <chrono>

namespace avp::common
{
    class Timer
    {
    private:
        using Clock = std::chrono::steady_clock;

        Clock::time_point startTime;

    public:
        Timer()
            : startTime(Clock::now())
        {
        }

        void reset()
        {
            startTime = Clock::now();
        }

        double elapsedMs() const
        {
            const auto endTime = Clock::now();

            return std::chrono::duration<
                double, std::milli
            >(endTime - startTime).count();
        }
    };
}
