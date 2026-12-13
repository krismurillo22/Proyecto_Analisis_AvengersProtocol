#include "set_cover.hpp"

#include <stdexcept>

namespace avp::set_cover
{
    namespace
    {
        // Data shared by every recursive call.
        struct Search
        {
            std::vector<std::string> required;
            CoverageTable table;

            std::vector<std::size_t> team;
            Solution best;

            Trace* trace = nullptr;
            std::uint64_t evaluated = 0;
            std::uint64_t sampleInterval = 1;
        };

        // Does anyone in the team have this skill?
        bool hasSkill(
            const Search& search,
            const std::vector<std::size_t>& team,
            std::size_t skill)
        {
            for (std::size_t hero : team)
            {
                if (search.table[hero][skill]) return true;
            }

            return false;
        }

        // Does the team cover every required skill?
        bool coversAll(const Search& search)
        {
            for (std::size_t s = 0;
                 s < search.required.size(); ++s)
            {
                if (!hasSkill(search, search.team, s))
                {
                    return false;
                }
            }

            return true;
        }

        void record(
            Search& search,
            const std::string& type,
            const std::string& message,
            const std::vector<std::size_t>& team)
        {
            std::vector<std::string> covered;

            for (std::size_t s = 0;
                 s < search.required.size(); ++s)
            {
                if (hasSkill(search, team, s))
                {
                    covered.push_back(search.required[s]);
                }
            }

            search.trace->push_back({
                type,
                message,
                team,
                covered,
                search.best.operations,
                -1
            });
        }

        // Record samples, not every subset.
        void recordSample(Search& search, bool complete)
        {
            ++search.evaluated;

            if (search.evaluated > 8 &&
                search.evaluated % search.sampleInterval != 0)
            {
                return;
            }

            record(
                search,
                complete ? "evaluate" : "reject",

                "Combinacion #" +
                std::to_string(search.evaluated) +
                (complete
                    ? ": cubre todo. Heroes: " +
                      std::to_string(search.team.size())
                    : ": faltan habilidades"),

                search.team
            );
        }

        void explore(Search& search, std::size_t index)
        {
            ++search.best.operations;

            // Base case: every hero was decided.
            if (index == search.table.size())
            {
                const bool complete = coversAll(search);

                if (search.trace) recordSample(search, complete);

                // Keep the smallest team that covers everything.
                if (complete &&
                    (!search.best.feasible ||
                     search.team.size() <
                        search.best.selectedIndices.size()))
                {
                    search.best.feasible = true;
                    search.best.selectedIndices = search.team;

                    if (search.trace)
                    {
                        record(
                            search,
                            "new_best",
                            "Nuevo mejor equipo. Heroes: " +
                            std::to_string(search.team.size()),
                            search.team
                        );
                    }
                }

                return;
            }

            // Option 1: include the hero.
            search.team.push_back(index);
            explore(search, index + 1);

            // Backtracking.
            search.team.pop_back();

            // Option 2: exclude the hero.
            explore(search, index + 1);
        }

        Solution solve(
            const Instance& instance,
            Trace* trace)
        {
            Search search;

            search.required = uniqueSkills(instance.required);

            search.table = buildTable(
                instance.heroes,
                search.required
            );

            search.trace = trace;

            if (trace)
            {
                trace->clear();

                const auto n = instance.heroes.size();

                if (n > 24)
                {
                    throw std::invalid_argument(
                        "Trace size limit exceeded"
                    );
                }

                const std::uint64_t totalSubsets = 1ULL << n;

                search.sampleInterval =
                    std::max<std::uint64_t>(
                        1,
                        totalSubsets / 16
                    );

                record(
                    search,
                    "start",
                    "Explorando " +
                    std::to_string(totalSubsets) +
                    " equipos posibles",
                    {}
                );
            }

            explore(search, 0);

            if (trace)
            {
                record(
                    search,
                    "finish",

                    (search.best.feasible
                        ? "Equipo optimo encontrado. "
                        : "Ningun equipo cubre todo. ") +
                    std::to_string(search.evaluated) +
                    " equipos evaluados",

                    search.best.selectedIndices
                );
            }

            return search.best;
        }
    }

    Solution solveExact(const Instance& instance)
    {
        return solve(instance, nullptr);
    }

    Solution solveExactTraced(
        const Instance& instance,
        Trace& trace)
    {
        return solve(instance, &trace);
    }
}
