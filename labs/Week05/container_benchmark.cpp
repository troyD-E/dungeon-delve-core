// Discussion 5 container timing harness.
//
// Each trial inserts the same integer keys, successfully searches for every
// key, and traverses the full container. Vector capacity reservation is
// outside the insertion timer; node allocation is part of list/set/map
// insertion. Find and iteration results are checksummed to validate the work.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <list>
#include <map>
#include <set>
#include <vector>

namespace {

constexpr int kElementCount = 100'000;
constexpr std::size_t kTrialCount = 3;
using Clock = std::chrono::steady_clock;

struct TrialResult {
    double insert_ms = 0.0;
    double find_ms = 0.0;
    double iterate_ms = 0.0;
    std::size_t found_count = 0;
    std::uint64_t find_checksum = 0;
    std::uint64_t iterate_checksum = 0;
};

double elapsed_ms(Clock::time_point start, Clock::time_point finish)
{
    return std::chrono::duration<double, std::milli>(finish - start).count();
}

template <typename Container, typename Prepare, typename Insert,
          typename Find, typename Iterate>
TrialResult run_trial(Prepare prepare, Insert insert, Find find, Iterate iterate)
{
    Container container;
    prepare(container);

    TrialResult result;

    auto start = Clock::now();
    for (int value = 0; value < kElementCount; ++value)
        insert(container, value);
    auto finish = Clock::now();
    result.insert_ms = elapsed_ms(start, finish);

    start = Clock::now();
    for (int value = 0; value < kElementCount; ++value) {
        if (find(container, value)) {
            ++result.found_count;
            result.find_checksum += static_cast<std::uint64_t>(value);
        }
    }
    finish = Clock::now();
    result.find_ms = elapsed_ms(start, finish);

    start = Clock::now();
    result.iterate_checksum = iterate(container);
    finish = Clock::now();
    result.iterate_ms = elapsed_ms(start, finish);

    return result;
}

template <typename Container, typename Prepare, typename Insert,
          typename Find, typename Iterate>
std::array<TrialResult, kTrialCount> run_trials(
    Prepare prepare, Insert insert, Find find, Iterate iterate)
{
    std::array<TrialResult, kTrialCount> results{};
    for (TrialResult& result : results)
        result = run_trial<Container>(prepare, insert, find, iterate);
    return results;
}

double median_ms(const std::array<TrialResult, kTrialCount>& results,
                 double TrialResult::*field)
{
    std::array<double, kTrialCount> samples{};
    for (std::size_t i = 0; i < kTrialCount; ++i)
        samples[i] = results[i].*field;
    std::sort(samples.begin(), samples.end());
    return samples[kTrialCount / 2];
}

bool checks_passed(const std::array<TrialResult, kTrialCount>& results)
{
    constexpr std::uint64_t expected_sum =
        static_cast<std::uint64_t>(kElementCount) *
        static_cast<std::uint64_t>(kElementCount - 1) / 2;

    for (const TrialResult& result : results) {
        if (result.found_count != static_cast<std::size_t>(kElementCount) ||
            result.find_checksum != expected_sum ||
            result.iterate_checksum != expected_sum)
            return false;
    }
    return true;
}

void print_result(const char* name,
                  const std::array<TrialResult, kTrialCount>& results)
{
    std::cout << std::left << std::setw(9) << name
              << std::right << std::fixed << std::setprecision(3)
              << std::setw(12) << median_ms(results, &TrialResult::insert_ms)
              << std::setw(12) << median_ms(results, &TrialResult::find_ms)
              << std::setw(14) << median_ms(results, &TrialResult::iterate_ms)
              << std::setw(14) << (checks_passed(results) ? "ok" : "FAILED")
              << '\n';
}

} // namespace

int main()
{
    const auto no_prepare = [](auto&) {};
    const auto vector_prepare = [](auto& values) {
        values.reserve(kElementCount);
    };
    const auto append = [](auto& values, int value) {
        values.push_back(value);
    };
    const auto insert_set = [](auto& values, int value) {
        values.insert(value);
    };
    const auto insert_map = [](auto& values, int value) {
        values.emplace(value, value);
    };

    const auto linear_find = [](const auto& values, int value) {
        return std::find(values.begin(), values.end(), value) != values.end();
    };
    const auto set_find = [](const auto& values, int value) {
        return values.find(value) != values.end();
    };
    const auto map_find = [](const auto& values, int value) {
        return values.find(value) != values.end();
    };
    const auto sequence_sum = [](const auto& values) {
        std::uint64_t sum = 0;
        for (int value : values)
            sum += static_cast<std::uint64_t>(value);
        return sum;
    };
    const auto map_sum = [](const auto& values) {
        std::uint64_t sum = 0;
        for (const auto& entry : values)
            sum += static_cast<std::uint64_t>(entry.first);
        return sum;
    };

    std::cout << "Elements: " << kElementCount
              << " | trials: " << kTrialCount
              << " | reported value: median ms\n"
              << "Vector reserve is done before the insert timer.\n"
              << "Find is a successful lookup for every key, in ascending order;\n"
              << "vector/list use std::find, while set/map use member find().\n\n"
              << std::left << std::setw(9) << "Container"
              << std::right << std::setw(12) << "Insert"
              << std::setw(12) << "Find"
              << std::setw(14) << "Iterate"
              << std::setw(14) << "Checks"
              << '\n' << std::flush;

    std::cerr << "Benchmarking vector...\n";
    const auto vector_results = run_trials<std::vector<int>>(
        vector_prepare, append, linear_find, sequence_sum);
    print_result("vector", vector_results);
    std::cout << std::flush;

    std::cerr << "Benchmarking list...\n";
    const auto list_results = run_trials<std::list<int>>(
        no_prepare, append, linear_find, sequence_sum);
    print_result("list", list_results);
    std::cout << std::flush;

    std::cerr << "Benchmarking set...\n";
    const auto set_results = run_trials<std::set<int>>(
        no_prepare, insert_set, set_find, sequence_sum);
    print_result("set", set_results);
    std::cout << std::flush;

    std::cerr << "Benchmarking map...\n";
    const auto map_results = run_trials<std::map<int, int>>(
        no_prepare, insert_map, map_find, map_sum);
    print_result("map", map_results);
    std::cout << std::flush;

    return checks_passed(vector_results) && checks_passed(list_results) &&
                   checks_passed(set_results) && checks_passed(map_results)
               ? 0
               : 1;
}
