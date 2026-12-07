#include "dungeon_delve.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace {

using Clock = std::chrono::steady_clock;
constexpr std::array<std::size_t, 3> kSizes = {1'000, 10'000, 100'000};
constexpr std::size_t kTrials = 5;
volatile std::uint64_t benchmark_sink = 0;

double to_milliseconds(Clock::time_point start, Clock::time_point finish)
{
    return std::chrono::duration<double, std::milli>(finish - start).count();
}

template <typename Container, typename Setup, typename Operation>
double median_ms_per_operation(std::size_t n, std::size_t repetitions,
                               Setup setup, Operation operation,
                               bool observe_each_result = false)
{
    std::array<double, kTrials> samples{};
    for (double& sample : samples) {
        Container container;
        setup(container, n, repetitions);

        std::uint64_t checksum = 0;
        const auto start = Clock::now();
        for (std::size_t i = 0; i < repetitions; ++i) {
            const std::uint64_t result = operation(container, i);
            checksum += result;
            if (observe_each_result)
                benchmark_sink = benchmark_sink + result;
        }
        const auto finish = Clock::now();

        if (!observe_each_result)
            benchmark_sink = benchmark_sink + checksum;
        sample = to_milliseconds(start, finish) /
                 static_cast<double>(repetitions);
    }

    std::sort(samples.begin(), samples.end());
    return samples[kTrials / 2];
}

template <typename Measure>
void print_row(const char* operation, const char* predicted, Measure measure)
{
    const double n1k = measure(kSizes[0]);
    const double n10k = measure(kSizes[1]);
    const double n100k = measure(kSizes[2]);
    std::printf("%-38s %-20s %12.9f %12.9f %12.9f\n",
                operation, predicted, n1k, n10k, n100k);
}

void build_inventory(InventoryList& inventory, std::size_t n,
                    std::size_t extra = 0)
{
    for (std::size_t i = 0; i < n + extra; ++i)
        inventory.insert({static_cast<int>(i), 1});
}

void build_actions(ActionStack& actions, Hero& target, std::size_t n)
{
    target.hp = 100;
    for (std::size_t i = 0; i < n; ++i) {
        actions.push(target, target.hp);
        --target.hp;
    }
}

void build_turns(TurnQueue& turns, Hero& combatant, std::size_t n)
{
    for (std::size_t i = 0; i < n; ++i)
        turns.enqueue(combatant, static_cast<int>(i));
}

void insert_balanced_range(SkillTree& tree, int first, int last)
{
    if (first >= last)
        return;
    const int middle = first + (last - first) / 2;
    tree.insert({middle * 2, middle % 17});
    insert_balanced_range(tree, first, middle);
    insert_balanced_range(tree, middle + 1, last);
}

void build_balanced_tree(SkillTree& tree, std::size_t n)
{
    insert_balanced_range(tree, 0, static_cast<int>(n));
}

void build_sorted_tree(SkillTree& tree, std::size_t n)
{
    for (std::size_t i = 0; i < n; ++i)
        tree.insert({static_cast<int>(i), static_cast<int>(i % 17)});
}

struct TraversalSummary {
    std::uint64_t checksum = 0;
    std::size_t count = 0;
};

void sum_skill(const Skill& skill, void* context)
{
    auto& summary = *static_cast<TraversalSummary*>(context);
    summary.checksum += static_cast<std::uint64_t>(skill.id);
    ++summary.count;
}

std::size_t repeat_count(std::size_t n, std::size_t target_work)
{
    const std::size_t repetitions = target_work / n;
    return repetitions == 0 ? 1 : repetitions;
}

void inventory_benchmarks()
{
    std::puts("\nInventoryList");
    print_row("InventoryList::insert", "O(1)", [](std::size_t n) {
        return median_ms_per_operation<InventoryList>(
            n, 2'000,
            [](InventoryList& list, std::size_t size, std::size_t) {
                build_inventory(list, size);
            },
            [](InventoryList& list, std::size_t i) {
                list.insert({static_cast<int>(i) + 200'000, 1});
                return static_cast<std::uint64_t>(list.size());
            });
    });
    print_row("InventoryList::remove (tail hit)", "O(n)", [](std::size_t n) {
        constexpr std::size_t repeats = 64;
        return median_ms_per_operation<InventoryList>(
            n, repeats,
            [](InventoryList& list, std::size_t size, std::size_t count) {
                build_inventory(list, size, count);
            },
            [](InventoryList& list, std::size_t i) {
                return static_cast<std::uint64_t>(
                    list.remove(static_cast<int>(i)));
            });
    });
    print_row("InventoryList::find (tail hit)", "O(n)", [](std::size_t n) {
        return median_ms_per_operation<InventoryList>(
            n, 64,
            [](InventoryList& list, std::size_t size, std::size_t) {
                build_inventory(list, size);
            },
            [](InventoryList& list, std::size_t) {
                const InventoryItem* item = list.find(0);
                return item == nullptr ? 0U
                                        : static_cast<std::uint64_t>(item->quantity + 1);
            });
    });
    print_row("InventoryList::traverse", "O(n)", [](std::size_t n) {
        const std::size_t repeats = repeat_count(n, 1'000'000);
        return median_ms_per_operation<InventoryList>(
            n, repeats,
            [](InventoryList& list, std::size_t size, std::size_t) {
                build_inventory(list, size);
            },
            [](InventoryList& list, std::size_t) {
                std::uint64_t sum = 0;
                list.traverse([](const InventoryItem& item, void* context) {
                    *static_cast<std::uint64_t*>(context) +=
                        static_cast<std::uint64_t>(item.id);
                }, &sum);
                return sum;
            });
    });
    print_row("InventoryList::size", "O(1)", [](std::size_t n) {
        return median_ms_per_operation<InventoryList>(
            n, 20'000,
            [](InventoryList& list, std::size_t size, std::size_t) {
                build_inventory(list, size);
            },
            [](InventoryList& list, std::size_t) {
                return static_cast<std::uint64_t>(list.size());
            }, true);
    });
    print_row("InventoryList::empty", "O(1)", [](std::size_t n) {
        return median_ms_per_operation<InventoryList>(
            n, 20'000,
            [](InventoryList& list, std::size_t size, std::size_t) {
                build_inventory(list, size);
            },
            [](InventoryList& list, std::size_t) {
                return static_cast<std::uint64_t>(list.empty());
            }, true);
    });
    print_row("InventoryList::clear", "O(n)", [](std::size_t n) {
        return median_ms_per_operation<InventoryList>(
            n, 1,
            [](InventoryList& list, std::size_t size, std::size_t) {
                build_inventory(list, size);
            },
            [](InventoryList& list, std::size_t) {
                list.clear();
                return static_cast<std::uint64_t>(list.empty());
            });
    });
}

void action_stack_benchmarks()
{
    std::puts("\nActionStack");
    print_row("ActionStack::push", "O(1)", [](std::size_t n) {
        HeroPtr target = make_hero("Benchmark", 100, 1, 0);
        return median_ms_per_operation<ActionStack>(
            n, 2'000,
            [&target](ActionStack& actions, std::size_t size, std::size_t) {
                build_actions(actions, *target, size);
            },
            [&target](ActionStack& actions, std::size_t) {
                actions.push(*target, target->hp);
                return static_cast<std::uint64_t>(actions.size());
            });
    });
    print_row("ActionStack::pop", "O(1)", [](std::size_t n) {
        HeroPtr target = make_hero("Benchmark", 100, 1, 0);
        constexpr std::size_t repeats = 256;
        return median_ms_per_operation<ActionStack>(
            n, repeats,
            [&target](ActionStack& actions, std::size_t size, std::size_t count) {
                build_actions(actions, *target, size + count);
            },
            [](ActionStack& actions, std::size_t) {
                CombatAction action;
                return static_cast<std::uint64_t>(actions.pop(action));
            });
    });
    print_row("ActionStack::peek", "O(1)", [](std::size_t n) {
        HeroPtr target = make_hero("Benchmark", 100, 1, 0);
        return median_ms_per_operation<ActionStack>(
            n, 20'000,
            [&target](ActionStack& actions, std::size_t size, std::size_t) {
                build_actions(actions, *target, size);
            },
            [](ActionStack& actions, std::size_t) {
                CombatAction action;
                return static_cast<std::uint64_t>(actions.peek(action));
            });
    });
    print_row("ActionStack::undo_last_n(n)", "O(n)", [](std::size_t n) {
        HeroPtr target = make_hero("Benchmark", 100, 1, 0);
        return median_ms_per_operation<ActionStack>(
            n, 1,
            [&target](ActionStack& actions, std::size_t size, std::size_t) {
                build_actions(actions, *target, size);
            },
            [n](ActionStack& actions, std::size_t) {
                return static_cast<std::uint64_t>(actions.undo_last_n(n));
            });
    });
    print_row("ActionStack::size", "O(1)", [](std::size_t n) {
        HeroPtr target = make_hero("Benchmark", 100, 1, 0);
        return median_ms_per_operation<ActionStack>(
            n, 20'000,
            [&target](ActionStack& actions, std::size_t size, std::size_t) {
                build_actions(actions, *target, size);
            },
            [](ActionStack& actions, std::size_t) {
                return static_cast<std::uint64_t>(actions.size());
            }, true);
    });
    print_row("ActionStack::empty", "O(1)", [](std::size_t n) {
        HeroPtr target = make_hero("Benchmark", 100, 1, 0);
        return median_ms_per_operation<ActionStack>(
            n, 20'000,
            [&target](ActionStack& actions, std::size_t size, std::size_t) {
                build_actions(actions, *target, size);
            },
            [](ActionStack& actions, std::size_t) {
                return static_cast<std::uint64_t>(actions.empty());
            }, true);
    });
    print_row("ActionStack::clear", "O(n)", [](std::size_t n) {
        HeroPtr target = make_hero("Benchmark", 100, 1, 0);
        return median_ms_per_operation<ActionStack>(
            n, 1,
            [&target](ActionStack& actions, std::size_t size, std::size_t) {
                build_actions(actions, *target, size);
            },
            [](ActionStack& actions, std::size_t) {
                actions.clear();
                return static_cast<std::uint64_t>(actions.empty());
            });
    });
}

void turn_queue_benchmarks()
{
    std::puts("\nTurnQueue");
    print_row("TurnQueue::enqueue (low initiative)", "O(n)", [](std::size_t n) {
        HeroPtr combatant = make_hero("Benchmark", 100, 1, 0);
        return median_ms_per_operation<TurnQueue>(
            n, 64,
            [&combatant](TurnQueue& turns, std::size_t size, std::size_t) {
                build_turns(turns, *combatant, size);
            },
            [&combatant](TurnQueue& turns, std::size_t i) {
                turns.enqueue(*combatant, -static_cast<int>(i) - 1);
                return static_cast<std::uint64_t>(turns.size());
            });
    });
    print_row("TurnQueue::dequeue", "O(1)", [](std::size_t n) {
        HeroPtr combatant = make_hero("Benchmark", 100, 1, 0);
        constexpr std::size_t repeats = 256;
        return median_ms_per_operation<TurnQueue>(
            n, repeats,
            [&combatant](TurnQueue& turns, std::size_t size, std::size_t count) {
                build_turns(turns, *combatant, size + count);
            },
            [](TurnQueue& turns, std::size_t) {
                Turn turn;
                return static_cast<std::uint64_t>(turns.dequeue(turn));
            });
    });
    print_row("TurnQueue::front", "O(1)", [](std::size_t n) {
        HeroPtr combatant = make_hero("Benchmark", 100, 1, 0);
        return median_ms_per_operation<TurnQueue>(
            n, 20'000,
            [&combatant](TurnQueue& turns, std::size_t size, std::size_t) {
                build_turns(turns, *combatant, size);
            },
            [](TurnQueue& turns, std::size_t) {
                Turn turn;
                return static_cast<std::uint64_t>(turns.front(turn));
            });
    });
    print_row("TurnQueue::size", "O(1)", [](std::size_t n) {
        HeroPtr combatant = make_hero("Benchmark", 100, 1, 0);
        return median_ms_per_operation<TurnQueue>(
            n, 20'000,
            [&combatant](TurnQueue& turns, std::size_t size, std::size_t) {
                build_turns(turns, *combatant, size);
            },
            [](TurnQueue& turns, std::size_t) {
                return static_cast<std::uint64_t>(turns.size());
            }, true);
    });
    print_row("TurnQueue::empty", "O(1)", [](std::size_t n) {
        HeroPtr combatant = make_hero("Benchmark", 100, 1, 0);
        return median_ms_per_operation<TurnQueue>(
            n, 20'000,
            [&combatant](TurnQueue& turns, std::size_t size, std::size_t) {
                build_turns(turns, *combatant, size);
            },
            [](TurnQueue& turns, std::size_t) {
                return static_cast<std::uint64_t>(turns.empty());
            }, true);
    });
    print_row("TurnQueue::clear", "O(n)", [](std::size_t n) {
        HeroPtr combatant = make_hero("Benchmark", 100, 1, 0);
        return median_ms_per_operation<TurnQueue>(
            n, 1,
            [&combatant](TurnQueue& turns, std::size_t size, std::size_t) {
                build_turns(turns, *combatant, size);
            },
            [](TurnQueue& turns, std::size_t) {
                turns.clear();
                return static_cast<std::uint64_t>(turns.empty());
            });
    });
}

void skill_tree_benchmarks()
{
    std::puts("\nSkillTree");
    print_row("SkillTree::insert (balanced existing tree)", "O(log n) avg", [](std::size_t n) {
        const std::size_t repeats = n < 128 ? n : 128;
        return median_ms_per_operation<SkillTree>(
            n, repeats,
            [](SkillTree& tree, std::size_t size, std::size_t) {
                build_balanced_tree(tree, size);
            },
            [n, repeats](SkillTree& tree, std::size_t i) {
                const std::size_t index = i * n / repeats;
                return static_cast<std::uint64_t>(
                    tree.insert({static_cast<int>(index * 2 + 1), 1}));
            });
    });
    print_row("SkillTree::find (balanced)", "O(log n) avg", [](std::size_t n) {
        return median_ms_per_operation<SkillTree>(
            n, 256,
            [](SkillTree& tree, std::size_t size, std::size_t) {
                build_balanced_tree(tree, size);
            },
            [n](SkillTree& tree, std::size_t) {
                const Skill* skill = tree.find(static_cast<int>((n - 1) * 2));
                return skill == nullptr ? 0U
                                        : static_cast<std::uint64_t>(skill->rank + 1);
            });
    });
    print_row("SkillTree::find (sorted insert)", "O(n) worst", [](std::size_t n) {
        return median_ms_per_operation<SkillTree>(
            n, 64,
            [](SkillTree& tree, std::size_t size, std::size_t) {
                build_sorted_tree(tree, size);
            },
            [n](SkillTree& tree, std::size_t) {
                const Skill* skill = tree.find(static_cast<int>(n - 1));
                return skill == nullptr ? 0U
                                        : static_cast<std::uint64_t>(skill->rank + 1);
            });
    });
    print_row("SkillTree::in_order_recursive", "O(n)", [](std::size_t n) {
        const std::size_t repeats = repeat_count(n, 200'000);
        return median_ms_per_operation<SkillTree>(
            n, repeats,
            [](SkillTree& tree, std::size_t size, std::size_t) {
                build_balanced_tree(tree, size);
            },
            [](SkillTree& tree, std::size_t) {
                TraversalSummary summary;
                tree.in_order_recursive(sum_skill, &summary);
                return summary.checksum + summary.count;
            });
    });
    print_row("SkillTree::in_order_iterative", "O(n)", [](std::size_t n) {
        const std::size_t repeats = repeat_count(n, 200'000);
        return median_ms_per_operation<SkillTree>(
            n, repeats,
            [](SkillTree& tree, std::size_t size, std::size_t) {
                build_balanced_tree(tree, size);
            },
            [](SkillTree& tree, std::size_t) {
                TraversalSummary summary;
                tree.in_order_iterative(sum_skill, &summary);
                return summary.checksum + summary.count;
            });
    });
    print_row("SkillTree::size", "O(1)", [](std::size_t n) {
        return median_ms_per_operation<SkillTree>(
            n, 20'000,
            [](SkillTree& tree, std::size_t size, std::size_t) {
                build_balanced_tree(tree, size);
            },
            [](SkillTree& tree, std::size_t) {
                return static_cast<std::uint64_t>(tree.size());
            }, true);
    });
    print_row("SkillTree::empty", "O(1)", [](std::size_t n) {
        return median_ms_per_operation<SkillTree>(
            n, 20'000,
            [](SkillTree& tree, std::size_t size, std::size_t) {
                build_balanced_tree(tree, size);
            },
            [](SkillTree& tree, std::size_t) {
                return static_cast<std::uint64_t>(tree.empty());
            }, true);
    });
    print_row("SkillTree::clear (sorted insert)", "O(n)", [](std::size_t n) {
        return median_ms_per_operation<SkillTree>(
            n, 1,
            [](SkillTree& tree, std::size_t size, std::size_t) {
                build_sorted_tree(tree, size);
            },
            [](SkillTree& tree, std::size_t) {
                tree.clear();
                return static_cast<std::uint64_t>(tree.empty());
            });
    });
}

} // namespace

int main()
{
    std::puts("Build 6 complexity benchmark");
    std::puts("Release build; each cell is the median of five trials in ms/op.");
    std::puts("Setup is outside the timer. Traversals visit all n nodes;");
    std::puts("find uses a successful tail/deep-node lookup; queue enqueue");
    std::puts("inserts below the current initiative range.");
    std::puts("\noperation                              predicted                   n=1k        n=10k       n=100k");

    inventory_benchmarks();
    action_stack_benchmarks();
    turn_queue_benchmarks();
    skill_tree_benchmarks();
    std::printf("\nbenchmark checksum: %llu\n",
                static_cast<unsigned long long>(benchmark_sink));
    return 0;
}
