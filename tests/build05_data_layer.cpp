#include <array>
#include <cstdio>
#include <cstring>
#include <string>

#include "dungeon_delve.h"

namespace {

int failures = 0;

void check(bool condition, const char* message)
{
    std::printf("  %s  %s\n", condition ? "ok" : "FAIL", message);
    if (!condition)
        ++failures;
}

int test_registry_and_bestiary()
{
    std::printf("\n[build05_registry_and_bestiary]\n");

    Registry<int> values;
    check(values.insert("first", 10), "Registry<int> inserts a new key");
    check(!values.insert("first", 99), "Registry<int> does not replace an existing key");
    const int* first = values.find("first");
    check(first != nullptr && *first == 10, "Registry<int> performs keyed lookup");

    std::size_t visited = 0;
    for (const auto& entry : values) {
        (void)entry;
        ++visited;
    }
    check(visited == 1, "Registry<int> supports iteration");

    Bestiary bestiary = build_bestiary();
    Monster* kobold = find_in_bestiary(bestiary, "kobold");
    check(kobold != nullptr && std::strcmp(kobold->name, "Kobold") == 0,
          "Registry<MonsterPtr> finds a species by map key");
    check(count_species_in_bestiary(bestiary, "kobold") == 1,
          "bestiary count uses the unique species index");
    check(find_in_bestiary(bestiary, "missing") == nullptr,
          "bestiary lookup reports an unknown species");
        MonsterPtr spawned = spawn_from_bestiary(bestiary, "kobold");
        check(spawned != nullptr && spawned->attack_dice == kobold->attack_dice,
            "spawned monster preserves the indexed prototype's dice count");

    std::printf("> bestiary.find(\"kobold\")\n  %s %d HP %dd%d lootable [O(log n)]\n",
                kobold->name, kobold->max_hp, kobold->attack_dice, 6);
    return failures;
}

int test_roster_comparators()
{
    std::printf("\n[build05_roster_comparators]\n");

    HeroPtr ash = make_hero("Ash", 100, 10, 3);
    HeroPtr bree = make_hero("Bree", 84, 20, 2);
    HeroPtr cato = make_hero("Cato", 61, 15, 1);
    Roster roster;
    roster.add(*ash);
    roster.add(*bree);
    roster.add(*cato);

    const auto by_name = roster.sorted_by(compare_entities_by_name);
    const auto by_hp = roster.sorted_by(ByHP{});
    const auto by_strength = roster.sorted_by([](const Entity* lhs, const Entity* rhs) {
        const auto* lhs_combatant = dynamic_cast<const Combatant*>(lhs);
        const auto* rhs_combatant = dynamic_cast<const Combatant*>(rhs);
        return lhs_combatant->strength > rhs_combatant->strength;
    });

    check(std::strcmp(by_name[0]->name, "Ash") == 0 &&
          std::strcmp(by_name[1]->name, "Bree") == 0 &&
          std::strcmp(by_name[2]->name, "Cato") == 0,
          "free-function pointer comparator sorts by name");
    check(std::strcmp(by_hp[0]->name, "Ash") == 0 &&
          std::strcmp(by_hp[1]->name, "Bree") == 0 &&
          std::strcmp(by_hp[2]->name, "Cato") == 0,
          "ByHP function object produces a separate sorted view");
    check(std::strcmp(by_strength[0]->name, "Bree") == 0 &&
          std::strcmp(by_strength[1]->name, "Cato") == 0 &&
          std::strcmp(by_strength[2]->name, "Ash") == 0,
          "lambda comparator sorts by strength");

    std::printf("> roster.sorted_by(ByHP{})\n  ");
    for (std::size_t i = 0; i < by_hp.size(); ++i) {
        const auto* combatant = dynamic_cast<const Combatant*>(by_hp[i]);
        std::printf("%s %d%s", by_hp[i]->name, combatant->hp,
                    i + 1 == by_hp.size() ? "\n" : " | ");
    }
    return failures;
}

int test_species_deduplication()
{
    std::printf("\n[build05_species_seen]\n");

    const std::array<const char*, 11> encountered = {
        "kobold", "goblin", "bat", "adept", "priest", "warg", "brood",
        "kobold", "goblin", "bat", "kobold"
    };
    SpeciesTracker species_seen;
    for (const char* species : encountered)
        species_seen.encounter(species);

    check(species_seen.size() == 7, "set retains seven unique species");
    check(species_seen.encounters() == 11, "tracker records eleven encounters");
    check(species_seen.duplicates_absorbed() == 4,
          "set absorbs four duplicate encounters");

    std::printf("> species_seen.size()\n  %zu (%zu encounters, %zu duplicates absorbed)\n",
                species_seen.size(), species_seen.encounters(),
                species_seen.duplicates_absorbed());
    return failures;
}

int test_loot_bridge()
{
    std::printf("\n[build05_legacy_loot_bridge]\n");

    std::array<const char*, 12> raw_names{};
    std::array<int, 12> raw_values{};
    for (int i = 0; i < loot_count(); ++i) {
        raw_names[static_cast<std::size_t>(i)] = loot_at(i);
        raw_values[static_cast<std::size_t>(i)] =
            loot_value_of(loot_at(i));
    }
    const auto original_names = raw_names;

    Pool<LootEntry> loot_pool;
    check(LegacyLootBridge::load(loot_pool) == 12,
          "bridge imports all raw loot records");

    std::array<const char*, 12> exported_names{};
    std::array<int, 12> exported_values{};
    check(LegacyLootBridge::store(loot_pool, exported_names.data(),
                                  exported_values.data(), exported_names.size()) == 12,
          "bridge exports all templated loot records");

    bool round_trip_matches = true;
    bool exports_pool_storage = true;
    bool raw_table_unchanged = true;
    for (std::size_t i = 0; i < loot_pool.size(); ++i) {
        round_trip_matches = round_trip_matches &&
            std::string(exported_names[i]) == loot_pool[i].name &&
            exported_values[i] == loot_pool[i].value;
        exports_pool_storage = exports_pool_storage &&
            exported_names[i] == loot_pool[i].name.c_str();
        raw_table_unchanged = raw_table_unchanged &&
            loot_at(static_cast<int>(i)) == original_names[i];
    }
    check(round_trip_matches, "bridge round trip preserves loot names and values");
    check(exports_pool_storage, "exported name pointers reference pool-owned strings");
    check(raw_table_unchanged, "legacy raw loot table remains untouched");
    check(loot_value_of("not a loot item") == 0,
          "indexed loot lookup handles missing names");
    return failures;
}

} // namespace

int main()
{
    test_registry_and_bestiary();
    test_roster_comparators();
    test_species_deduplication();
    test_loot_bridge();
    std::printf("\n%s\n", failures == 0 ? "PASSED" : "FAILED");
    return failures == 0 ? 0 : 1;
}
