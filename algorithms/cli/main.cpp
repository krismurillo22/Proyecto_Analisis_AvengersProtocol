
#include <iostream>
#include <string>
#include <stdexcept>
#include <unordered_set>

#include <nlohmann/json.hpp>

#include "../knapsack/knapsack.hpp"
#include "../common/timer.hpp"

using json = nlohmann::json;
using namespace avp::knapsack;
using namespace avp::common;

json solveKnapsack(
    const json& input,
    const std::string& method
) {
    Instance instance;

    instance.budget = input.at("budget").get<int>();

    const auto& heroes = input.at("heroes");

    if (!heroes.is_array()) {
        throw std::invalid_argument("Heroes must be an array");
    }

    // Prevent excessive execution times in the simulator.
    if (heroes.size() > 1000 ||
        (method == "exact" && heroes.size() > 24)) {
        return {
            {"problem", "knapsack"},
            {"method", method},
            {"status", "limit"},
            {"executionTimeMs", nullptr},
            {"objectiveValue", nullptr},
            {"solutionIds", json::array()},
            {"steps", json::array()}
        };
    }

    std::unordered_set<std::string> usedIds;

    for (const auto& item : heroes) {
        Hero hero;

        hero.id = item.at("id").get<std::string>();
        hero.name = item.at("name").get<std::string>();
        hero.cost = item.at("cost").get<int>();
        hero.power = item.at("power").get<int>();

        if (hero.id.empty() ||
            !usedIds.insert(hero.id).second) {
            throw std::invalid_argument(
                "Invalid or duplicate hero ID"
            );
        }

        instance.heroes.push_back(hero);
    }

    if (method != "exact" &&
        method != "approximate") {
        throw std::invalid_argument("Invalid method");
    }

    // Measure execution without animation recording.
    Timer timer;

    Solution solution =
        method == "exact"
        ? solveExact(instance)
        : solveApproximate(instance);

    const double elapsedMs = timer.elapsedMs();

    // Execute again to record animation events.
    Trace trace;

    Solution tracedSolution =
        method == "exact"
        ? solveExactTraced(instance, trace)
        : solveApproximateTraced(instance, trace);

    // Verify that recording did not change the result.
    if (solution.totalPower != tracedSolution.totalPower ||
        solution.totalCost != tracedSolution.totalCost ||
        solution.selectedIndices != tracedSolution.selectedIndices ||
        solution.operations != tracedSolution.operations ||
        solution.feasible != tracedSolution.feasible)
    {
        throw std::runtime_error("Trace result mismatch");
    }

    json solutionIds = json::array();
    json steps = json::array();

    for (std::size_t index : solution.selectedIndices)
    {
        solutionIds.push_back(
            instance.heroes.at(index).id
        );
    }

    for (const TraceEvent& event : trace)
    {
        json ids = json::array();

        for (std::size_t index : event.selectedIndices)
        {
            ids.push_back(
                instance.heroes.at(index).id
            );
        }

        json candidateId = nullptr;

        if (event.candidateIndex >= 0)
        {
            candidateId = instance.heroes.at(
                static_cast<std::size_t>(
                    event.candidateIndex
                )
            ).id;
        }

        steps.push_back({
            {"type", event.type},
            {"message", event.message},
            {"ids", ids},
            {"totalCost", event.totalCost},
            {"totalPower", event.totalPower},
            {"operations", event.operations},
            {"candidateId", candidateId}
        });
    }

    return {
        {"problem", "knapsack"},
        {"method", method},
        {"status", solution.feasible
            ? "success"
            : "infeasible"},
        {"executionTimeMs", elapsedMs},
        {"objectiveValue", solution.totalPower},
        {"solutionIds", solutionIds},
        {"steps", steps}
    };
}

int main() {
    try {
        json request;
        std::cin >> request;

        const std::string problem =
            request.at("problem").get<std::string>();

        const std::string method =
            request.at("method").get<std::string>();

        json response;

        if (problem == "knapsack") {
            response = solveKnapsack(
                request.at("input"),
                method
            );
        } else {
            throw std::invalid_argument(
                "Problem not implemented"
            );
        }

        std::cout << response.dump() << '\n';

        return 0;

    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
