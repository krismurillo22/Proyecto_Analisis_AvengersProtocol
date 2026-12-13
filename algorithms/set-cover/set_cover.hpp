#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace avp::set_cover
{
    struct Hero
    {
        std::string id;
        std::string name;

        std::vector<std::string> skills;
    };

    struct Instance
    {
        std::vector<Hero> heroes;

        // Universe: skills that must be covered.
        std::vector<std::string> required;
    };

    struct Solution
    {
        std::vector<std::size_t> selectedIndices;

        std::uint64_t operations = 0;
        bool feasible = false;
    };

    // Animation event.
    struct TraceEvent
    {
        std::string type;
        std::string message;

        std::vector<std::size_t> selectedIndices;
        std::vector<std::string> coveredSkills;

        std::uint64_t operations = 0;

        int candidateIndex = -1;
    };

    using Trace = std::vector<TraceEvent>;

    // table[hero][skill] is true when the hero has the skill.
    using CoverageTable = std::vector<std::vector<bool>>;

    // Remove repeated skills, keeping the original order.
    inline std::vector<std::string> uniqueSkills(
        const std::vector<std::string>& skills)
    {
        std::vector<std::string> result;

        for (const std::string& skill : skills)
        {
            if (std::find(result.begin(), result.end(), skill)
                == result.end())
            {
                result.push_back(skill);
            }
        }

        return result;
    }

    inline CoverageTable buildTable(
        const std::vector<Hero>& heroes,
        const std::vector<std::string>& required)
    {
        CoverageTable table(
            heroes.size(),
            std::vector<bool>(required.size(), false)
        );

        for (std::size_t h = 0; h < heroes.size(); ++h)
        {
            const auto& skills = heroes[h].skills;

            for (std::size_t s = 0; s < required.size(); ++s)
            {
                table[h][s] =
                    std::find(
                        skills.begin(),
                        skills.end(),
                        required[s]
                    ) != skills.end();
            }
        }

        return table;
    }

    // Solver interfaces.
    Solution solveExact(const Instance& instance);
    Solution solveApproximate(const Instance& instance);

    // Own algorithm: rarest skill first.
    Solution solveRarestFirst(const Instance& instance);

    // Solver interfaces with animation support.
    Solution solveExactTraced(
        const Instance& instance,
        Trace& trace
    );

    Solution solveApproximateTraced(
        const Instance& instance,
        Trace& trace
    );

    Solution solveRarestFirstTraced(
        const Instance& instance,
        Trace& trace
    );
}
