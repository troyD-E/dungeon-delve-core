#include "dungeon_delve.h"

#include <array>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace {

int failures = 0;

void check(bool condition, const char* message)
{
    std::printf("  %s  %s\n", condition ? "ok" : "FAIL", message);
    if (!condition)
        ++failures;
}

struct InventoryResult {
    int count = 0;
    int quantity_total = 0;
};

void count_inventory(const InventoryItem& item, void* context)
{
    auto& result = *static_cast<InventoryResult*>(context);
    ++result.count;
    result.quantity_total += item.quantity;
}

struct SkillResult {
    std::array<int, 16> ids{};
    std::size_t count = 0;
    int previous_id = 0;
    bool ordered = true;
    bool overflow = false;
};

void collect_skill(const Skill& skill, void* context)
{
    auto& result = *static_cast<SkillResult*>(context);
    if (result.count > 0 && skill.id <= result.previous_id)
        result.ordered = false;
    if (result.count >= result.ids.size()) {
        result.overflow = true;
    } else {
        result.ids[result.count] = skill.id;
    }
    result.previous_id = skill.id;
    ++result.count;
}

void test_inventory_list()
{
    std::printf("\n[InventoryList]\n");
    InventoryList inventory;
    InventoryItem removed;

    check(inventory.empty() && inventory.size() == 0,
          "starts empty");
    check(inventory.find(1) == nullptr && !inventory.remove(1),
          "empty lookup and removal are safe");

    inventory.insert({1, 2});
    inventory.insert({3, 4});
    inventory.insert({1, 7});
    check(inventory.size() == 3, "insert adds every item, including duplicate IDs");
    check(inventory.find(1) != nullptr && inventory.find(1)->quantity == 7,
          "find returns the newest matching item");

    InventoryResult result;
    inventory.traverse(count_inventory, &result);
    check(result.count == 3 && result.quantity_total == 13,
          "traverse visits each item");
    check(inventory.remove(3, &removed) && removed.quantity == 4,
          "remove returns and deletes a middle item");
    check(inventory.remove(1) && inventory.find(1)->quantity == 2,
          "remove deletes only the first matching item");
    check(!inventory.remove(99), "remove reports a missing item");

    inventory.clear();
    inventory.clear();
    check(inventory.empty() && inventory.size() == 0,
          "clear releases nodes and is safe when repeated");
}

void test_action_stack()
{
    std::printf("\n[ActionStack]\n");
    HeroPtr target = make_hero("Stack Test", 100, 1, 0);
    ActionStack actions;
    CombatAction action;

    check(actions.empty() && !actions.peek(action) && !actions.pop(action),
          "empty stack handles peek and pop");

    actions.push(*target, target->hp);
    target->hp -= 10;
    actions.push(*target, target->hp);
    target->hp -= 5;
    actions.push(*target, target->hp);
    target->hp += 3;

    check(actions.size() == 3 && actions.peek(action) &&
              action.previous_hp == 85,
          "peek returns the latest action without removing it");
    check(actions.undo_last_n(2) == 2 && target->hp == 90 &&
              actions.size() == 1,
          "undo restores the latest two recorded states in reverse order");
    check(actions.undo_last_n(10) == 1 && target->hp == 100 &&
              actions.empty(),
          "undo stops at the available history");
    check(actions.undo_last_n(0) == 0 && target->hp == 100,
          "undo of zero actions changes nothing");

    actions.push(*target, target->hp);
    target->hp -= 8;
    check(actions.pop(action) && action.target == target.get() &&
              target->hp == 92 && actions.empty(),
          "pop removes the latest action without applying an undo");
    actions.push(*target, target->hp);
    actions.clear();
    check(actions.empty(), "clear releases stored action nodes");
}

void test_turn_queue()
{
    std::printf("\n[TurnQueue]\n");
    HeroPtr first = make_hero("First", 100, 1, 0);
    HeroPtr second = make_hero("Second", 100, 1, 0);
    HeroPtr third = make_hero("Third", 100, 1, 0);
    HeroPtr fourth = make_hero("Fourth", 100, 1, 0);
    TurnQueue turns;
    Turn turn;

    check(turns.empty() && turns.size() == 0 && !turns.front(turn) &&
              !turns.dequeue(turn),
          "empty queue handles front and dequeue");

    turns.enqueue(*first, 10);
    turns.enqueue(*second, 30);
    turns.enqueue(*third, 20);
    turns.enqueue(*fourth, 20);
    check(turns.size() == 4 && turns.front(turn) &&
              turn.combatant == second.get() && turn.initiative == 30,
          "front selects the highest initiative");

    const std::array<Combatant*, 4> expected = {
        second.get(), third.get(), fourth.get(), first.get()
    };
    for (Combatant* combatant : expected)
        check(turns.dequeue(turn) && turn.combatant == combatant,
              "dequeue orders by initiative and preserves ties");

    turns.enqueue(*first, 1);
    turns.clear();
    turns.clear();
    check(turns.empty(), "clear releases turns and safely repeats");
}

void test_encounter_uses_initiative_queue()
{
    std::printf("\n[Encounter initiative]\n");
    HeroPtr hero = make_hero("Initiative Test", 10'000, 1, 0);
    Wave wave;

    MonsterPtr slow = make_monster("Slow", "slow", 10, 1, 0, 0, ABIL_NONE);
    MonsterPtr fast = make_monster("Fast", "fast", 10, 1, 0, 0, ABIL_NONE);
    MonsterPtr tied_first = make_monster("Tie A", "tie-a", 10, 1, 0, 0, ABIL_NONE);
    MonsterPtr tied_second = make_monster("Tie B", "tie-b", 10, 1, 0, 0, ABIL_NONE);
    slow->initiative = 5;
    fast->initiative = 30;
    tied_first->initiative = 20;
    tied_second->initiative = 20;
    wave.push_back(std::move(slow));
    wave.push_back(std::move(fast));
    wave.push_back(std::move(tied_first));
    wave.push_back(std::move(tied_second));

    std::vector<std::string> acted;
    run_monster_round(wave, *hero, 0, &acted);
    check(acted.size() == 4 && acted[0] == "Fast" &&
              acted[1] == "Tie A" && acted[2] == "Tie B" &&
              acted[3] == "Slow",
          "monster turns follow initiative order with stable ties");
}

void test_skill_tree()
{
    std::printf("\n[SkillTree]\n");
    SkillTree tree;
    check(tree.empty() && tree.size() == 0 && tree.find(1) == nullptr,
          "empty tree handles queries");
    check(tree.insert({4, 2}) &&
              tree.insert({2, 1}) && tree.insert({6, 3}) &&
              tree.insert({1, 4}) && tree.insert({3, 5}) &&
              tree.insert({5, 6}) && tree.insert({7, 7}),
          "insert builds a branching BST");
    check(!tree.insert({4, 99}) && tree.size() == 7,
          "duplicate keys are rejected");
    check(tree.find(5) != nullptr && tree.find(5)->rank == 6 &&
              tree.find(9) == nullptr,
          "find returns matching skills and handles misses");

    SkillResult recursive;
    SkillResult iterative;
    tree.in_order_recursive(collect_skill, &recursive);
    tree.in_order_iterative(collect_skill, &iterative);
    const std::array<int, 7> expected = {1, 2, 3, 4, 5, 6, 7};
    bool recursive_matches = recursive.count == expected.size();
    bool iterative_matches = iterative.count == expected.size();
    for (std::size_t i = 0; i < expected.size(); ++i) {
        recursive_matches = recursive_matches && recursive.ids[i] == expected[i];
        iterative_matches = iterative_matches && iterative.ids[i] == expected[i];
    }
    check(recursive_matches && !recursive.overflow,
          "recursive in-order traversal returns sorted keys");
    check(iterative_matches && !iterative.overflow,
          "iterative in-order traversal returns the same sorted keys");

    tree.clear();
    tree.clear();
    check(tree.empty() && tree.size() == 0 && tree.find(4) == nullptr,
          "clear releases every tree node");

    SkillTree sorted;
    for (int id = 0; id < 5000; ++id)
        sorted.insert({id, id % 10});
    check(sorted.size() == 5000 && sorted.find(4999) != nullptr,
          "sorted insertions remain searchable");
    SkillResult sorted_result;
    sorted.in_order_iterative(collect_skill, &sorted_result);
    check(sorted_result.count == sorted.size() &&
              sorted_result.ordered && sorted_result.ids[0] == 0 &&
              sorted_result.previous_id == 4999,
          "iterative traversal handles a degenerate tree");
}

} // namespace

int main()
{
    test_inventory_list();
    test_action_stack();
    test_turn_queue();
    test_encounter_uses_initiative_queue();
    test_skill_tree();
    std::printf("\n%d check(s) failed.\n", failures);
    return failures == 0 ? 0 : 1;
}
