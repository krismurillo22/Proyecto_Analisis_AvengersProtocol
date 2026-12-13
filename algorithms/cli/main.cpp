
#include <iostream>
#include <string>
#include <stdexcept>
#include <unordered_set>

#include <nlohmann/json.hpp>

#include "../knapsack/knapsack.hpp"
#include "../set-cover/set_cover.hpp"
#include "../tsp/tsp.hpp"
#include "../common/timer.hpp"

using json = nlohmann::json;
using namespace avp::knapsack;
using namespace avp::common;

namespace sc = avp::set_cover;
namespace tsp = avp::tsp;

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
    if (heroes.size() > 22) {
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
        method != "iterative") {
        throw std::invalid_argument("Invalid method");
    }

    // Measure execution without animation recording.
    Timer timer;

    Solution solution =
        method == "exact"
        ? solveExact(instance)
        : solveIterative(instance);

    const double elapsedMs = timer.elapsedMs();

    // Execute again to record animation events.
    Trace trace;

    Solution tracedSolution =
        method == "exact"
        ? solveExactTraced(instance, trace)
        : solveIterativeTraced(instance, trace);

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

json solveSetCover(
    const json& input,
    const std::string& method
) {
    if (method != "exact" &&
        method != "approximate" &&
        method != "own") {
        throw std::invalid_argument("Invalid method");
    }

    const auto& heroes = input.at("heroes");

    if (!heroes.is_array()) {
        throw std::invalid_argument("Heroes must be an array");
    }

    sc::Instance instance;

    instance.required =
        input.at("required").get<std::vector<std::string>>();

    json response = {
        {"problem", "set-cover"},
        {"method", method},
        {"status", "limit"},
        {"executionTimeMs", nullptr},
        {"objectiveValue", nullptr},
        {"solutionIds", json::array()},
        {"steps", json::array()}
    };

    // Prevent excessive execution times in the simulator.
    if (heroes.size() > 100 ||
        instance.required.size() > 30 ||
        (method == "exact" && heroes.size() > 20)) {
        return response;
    }

    std::unordered_set<std::string> usedIds;

    for (const auto& item : heroes) {
        sc::Hero hero;

        hero.id = item.at("id").get<std::string>();
        hero.name = item.at("name").get<std::string>();
        hero.skills =
            item.at("skills").get<std::vector<std::string>>();

        if (hero.id.empty() ||
            !usedIds.insert(hero.id).second) {
            throw std::invalid_argument(
                "Invalid or duplicate hero ID"
            );
        }

        instance.heroes.push_back(hero);
    }

    // Measure execution without animation recording.
    Timer timer;

    const sc::Solution solution =
        method == "exact" ? sc::solveExact(instance)
        : method == "own" ? sc::solveRarestFirst(instance)
        : sc::solveApproximate(instance);

    const double elapsedMs = timer.elapsedMs();

    // Execute again to record animation events.
    sc::Trace trace;

    const sc::Solution tracedSolution =
        method == "exact" ? sc::solveExactTraced(instance, trace)
        : method == "own" ? sc::solveRarestFirstTraced(instance, trace)
        : sc::solveApproximateTraced(instance, trace);

    // Verify that recording did not change the result.
    if (solution.selectedIndices != tracedSolution.selectedIndices ||
        solution.operations != tracedSolution.operations ||
        solution.feasible != tracedSolution.feasible)
    {
        throw std::runtime_error("Trace result mismatch");
    }

    auto toIds = [&](const std::vector<std::size_t>& indices) {
        json ids = json::array();

        for (std::size_t index : indices) {
            ids.push_back(instance.heroes.at(index).id);
        }

        return ids;
    };

    for (const sc::TraceEvent& event : trace)
    {
        json candidateId = nullptr;

        if (event.candidateIndex >= 0)
        {
            candidateId = instance.heroes.at(
                static_cast<std::size_t>(
                    event.candidateIndex
                )
            ).id;
        }

        response["steps"].push_back({
            {"type", event.type},
            {"message", event.message},
            {"ids", toIds(event.selectedIndices)},
            {"coveredSkills", event.coveredSkills},
            {"operations", event.operations},
            {"candidateId", candidateId}
        });
    }

    response["status"] =
        solution.feasible ? "success" : "infeasible";

    response["executionTimeMs"] = elapsedMs;
    response["solutionIds"] = toIds(solution.selectedIndices);

    if (solution.feasible) {
        response["objectiveValue"] =
            solution.selectedIndices.size();
    }

    return response;
}

json solveTsp(const json& input, const std::string& method)
{
    if (method != "exact" && method != "iterative")
    {
        throw std::invalid_argument("Invalid TSP method");
    }

    const auto& items = input.at("cities");
    if (!items.is_array())
    {
        throw std::invalid_argument("Cities must be an array");
    }

    json response = {
        {"problem", "tsp"},
        {"method", method},
        {"status", "limit"},
        {"executionTimeMs", nullptr},
        {"objectiveValue", nullptr},
        {"solutionIds", json::array()},
        {"steps", json::array()}
    };
    if (items.size() > tsp::maxCities) return response;

    std::vector<tsp::City> cities;
    cities.reserve(items.size());
    for (const auto& item : items)
    {
        if (!item.at("x").is_number() || !item.at("y").is_number())
        {
            throw std::invalid_argument("Invalid city coordinates");
        }
        cities.push_back({
            item.at("id").get<std::string>(),
            item.at("name").get<std::string>(),
            item.at("x").get<double>(),
            item.at("y").get<double>()
        });
    }

    const tsp::Instance instance(cities, input.at("startId").get<std::string>());
    const auto solver = method == "exact" ? tsp::solveExact : tsp::solveIterative;

    // Time only permutation generation and scoring, then replay with events.
    Timer timer;
    const auto solution = solver(instance, nullptr);
    const double elapsedMs = timer.elapsedMs();

    tsp::Trace trace;
    const auto traced = solver(instance, &trace);
    if (traced.route != solution.route ||
        traced.totalDistance != solution.totalDistance ||
        traced.routesEvaluated != solution.routesEvaluated)
    {
        throw std::runtime_error("TSP trace result mismatch");
    }

    auto toIds = [&](const tsp::Route& route) {
        json ids = json::array();
        for (const auto index : route) ids.push_back(cities.at(index).id);
        return ids;
    };

    for (const auto& event : trace)
    {
        response["steps"].push_back({
            {"type", event.type},
            {"message", event.message},
            {"ids", toIds(event.route)},
            {"totalDistance", event.totalDistance},
            {"operations", event.routesEvaluated}
        });
    }

    response["status"] = "success";
    response["executionTimeMs"] = elapsedMs;
    response["objectiveValue"] = solution.totalDistance;
    response["solutionIds"] = toIds(solution.route);
    return response;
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
        } else if (problem == "tsp") {
            response = solveTsp(request.at("input"), method);
        } else if (problem == "set-cover") {
            response = solveSetCover(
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
