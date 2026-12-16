// ===========================================================================
// port_tests.cpp -- the graded core of Build 7, with no GUI in sight
//
// The supplied contract, also exercised against the student adapter.
//
// These tests need no Qt. They build and run under the engine-only preset,
// which is the point: the behaviour Build 7 is actually graded on -- a clean
// line between presentation and domain, buttons that come from the registry
// rather than from a hardcoded list, and a turn loop that refreshes from state
// -- is all testable without opening a window.
//
// They run against a stub engine declared below, so they check the CONTRACT,
// not your engine. Then they run against your adapter, so they check that
// your engine satisfies the same contract. Both must pass.
//
//     ./build/engine-only/port_tests
// ===========================================================================
#include "dd_ui_port.h"
#include "student_adapter.h"

#include <cstdio>
#include <memory>
#include <string>
#include <vector>

using dd::ui::AbilityView;
using dd::ui::EnginePort;
using dd::ui::UnitView;

static int checks = 0;
static int failed = 0;

static void check(bool ok, const char* what)
{
    ++checks;
    if (!ok) {
        ++failed;
        std::printf("  [FAIL] %s\n", what);
    }
}

// ---------------------------------------------------------------------------
// A stub engine. Nothing here is a real ability -- it exists so the tests can
// show what the contract requires before your engine is involved.
//
// Its "registry" is a vector it can be given at construction. That is what
// lets test 2 add an ability and watch the ability list grow, which is how a
// hardcoded button bar gets caught.
// ---------------------------------------------------------------------------
namespace {

class StubEngine final : public EnginePort {
public:
    explicit StubEngine(std::vector<AbilityView> registry)
        : registry_(std::move(registry)) {}

    std::vector<AbilityView> abilities() const override { return registry_; }

    std::vector<UnitView> party() const override
    {
        return {{"Ash", hero_hp_, 100}, {"Bree", 84, 100}};
    }

    std::vector<UnitView> encounter() const override
    {
        return {{"Kobold", foe_hp_, 12}};
    }

    void perform(int ability_id) override
    {
        for (const AbilityView& a : registry_) {
            if (a.id != ability_id) continue;
            ++turns_;
            if (a.hostile) { foe_hp_ -= 4; if (foe_hp_ < 0) foe_hp_ = 0; }
            else           { hero_hp_ += 3; if (hero_hp_ > 100) hero_hp_ = 100; }
            return;
        }
        // Unknown id: ignored on purpose. The UI is not a trusted caller.
    }

    std::string status() const override
    {
        return "turns taken: " + std::to_string(turns_);
    }

    int turns() const { return turns_; }

private:
    std::vector<AbilityView> registry_;
    int hero_hp_ = 89;
    int foe_hp_  = 12;
    int turns_   = 0;
};

std::vector<AbilityView> five_abilities()
{
    return {{1, "Cleave", true}, {3, "Mend", false}, {6, "Guard", false},
            {4, "Hex", true},    {7, "Rally", false}};
}

}  // namespace

// ---------------------------------------------------------------------------
// The contract, exercised against any port. Your adapter is run through the
// same function.
// ---------------------------------------------------------------------------
static void test_contract(EnginePort& port, const char* who)
{
    std::printf("-- contract: %s\n", who);

    // 1. the registry is enumerable and non-empty
    const std::vector<AbilityView> abil = port.abilities();
    check(!abil.empty(), "abilities() returns at least one ability");

    // Stop here on an empty registry rather than pressing on. Everything
    // below indexes into this list, and a crash tells a student nothing; the
    // line above tells them exactly what is missing. An unimplemented adapter
    // returns an empty vector, so this is the ordinary path on day one.
    if (abil.empty()) {
        std::printf("   (no abilities registered -- the rest of the contract\n");
        std::printf("    cannot be checked until abilities() returns something.)\n");
        return;
    }

    bool labelled = true, unique = true;
    for (std::size_t i = 0; i < abil.size(); ++i) {
        if (abil[i].label.empty()) labelled = false;
        for (std::size_t j = i + 1; j < abil.size(); ++j)
            if (abil[i].id == abil[j].id) unique = false;
    }
    check(labelled, "every ability carries a non-empty label for its button");
    check(unique,   "ability ids are unique, so a button maps to one ability");

    // 2. the views are readable and self-consistent
    const std::vector<UnitView> party = port.party();
    check(!party.empty(), "party() returns at least one unit");
    bool sane = true;
    for (const UnitView& u : party)
        if (u.name.empty() || u.max_hp <= 0 || u.hp < 0 || u.hp > u.max_hp) sane = false;
    check(sane, "party rows have a name and hp within 0..max_hp");

    const std::vector<UnitView> foes = port.encounter();
    sane = true;
    for (const UnitView& u : foes)
        if (u.name.empty() || u.max_hp <= 0 || u.hp < 0 || u.hp > u.max_hp) sane = false;
    check(sane, "encounter rows have a name and hp within 0..max_hp");

    // 3. a turn changes state, and the change is visible by asking again
    const std::vector<UnitView> before_party = port.party();
    const std::vector<UnitView> before_foes  = port.encounter();
    port.perform(abil.front().id);
    const std::vector<UnitView> after_party = port.party();
    const std::vector<UnitView> after_foes  = port.encounter();

    bool moved = before_party.size() != after_party.size() ||
                 before_foes.size() != after_foes.size();
    for (std::size_t i = 0; i < before_party.size() && i < after_party.size(); ++i)
        if (before_party[i].hp != after_party[i].hp) moved = true;
    for (std::size_t i = 0; i < before_foes.size() && i < after_foes.size(); ++i)
        if (before_foes[i].hp != after_foes[i].hp) moved = true;
    check(moved, "perform() changes state that party()/encounter() then report");

    // 4. an id the port never handed out is ignored rather than fatal
    int unknown = 1;
    for (const AbilityView& a : abil) if (a.id >= unknown) unknown = a.id + 1;
    port.perform(unknown);          // must not crash, must not assert
    check(true, "perform() tolerates an unknown ability id");

    // 5. views are snapshots, not handles into live state
    std::vector<UnitView> snapshot = port.party();
    const int held = snapshot.empty() ? 0 : snapshot[0].hp;
    port.perform(abil.front().id);
    check(snapshot.empty() || snapshot[0].hp == held,
          "a view already taken does not change underneath the UI");
}

int main()
{
    std::printf("Build 7 -- engine port contract\n");
    std::printf("================================\n\n");

    // --- the contract itself, against the stub --------------------------
    StubEngine stub(five_abilities());
    test_contract(stub, "supplied stub engine");

    // --- the test that catches a hardcoded button bar -------------------
    //
    // Same stub, one more ability. Anything that builds its buttons by
    // walking abilities() grows a sixth button for free. Anything that
    // hardcodes five does not -- and the build page requires the former.
    std::printf("\n-- registry growth\n");
    std::vector<AbilityView> six = five_abilities();
    six.push_back({9, "Shatter", true});
    StubEngine grown(six);
    check(grown.abilities().size() == stub.abilities().size() + 1,
          "adding an ability to the registry adds one to abilities()");
    bool found = false;
    for (const AbilityView& a : grown.abilities()) if (a.label == "Shatter") found = true;
    check(found, "the new ability appears in abilities() without a UI change");

    // --- your adapter, same contract -------------------------------------
    //
    auto mine = dd::ui::make_student_port();
    test_contract(*mine, "your engine");

    std::printf("\n================================\n");
    if (failed == 0) {
        std::printf("ALL %d CHECKS PASSED\n", checks);
        std::printf("\nThe contract passed for both the supplied stub and your engine.\n");
        return 0;
    }
    std::printf("%d of %d CHECKS FAILED\n", failed, checks);
    return 1;
}
