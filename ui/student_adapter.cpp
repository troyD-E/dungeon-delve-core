// ===========================================================================
// student_adapter.cpp -- THIS IS THE FILE YOU WRITE.
//
// Everything else in ui/ is supplied and works. This one file is the join
// between your engine and the front end, and it is deliberately the only
// place the two meet.
//
// As shipped it compiles, the window opens, and it shows nothing: an empty
// ability bar and an empty party. That is correct for an unstarted build --
// you should be able to run it before you write a line, see the shape of the
// thing, and then fill it in.
//
//     ./build/course-debug/dungeon_delve_ui
//
// When you are done, port_tests run against your adapter must pass the same
// contract the supplied stub passes. Uncomment the block at the end of
// ui/tests/port_tests.cpp main() to check that.
//
// ---------------------------------------------------------------------------
// WHAT TO DO
//
// 1. Include your own engine's header below.
//
// 2. Give StudentPort whatever member it needs to hold your engine -- an
//    instance, a reference, a unique_ptr. Build 7 does not care which, as
//    long as the UI never sees it.
//
// 3. abilities() must ENUMERATE YOUR REGISTRY. Walk the registry you built in
//    Build 4 and return one AbilityView per entry. Do not write a list of
//    ability names here -- that is the hardcoding the build page forbids, and
//    port_tests catches it by adding an ability and checking the list grows.
//
// 4. party() and encounter() read your current state into plain UnitView
//    rows. Snapshots, not handles.
//
// 5. perform(id) runs ONE engine turn for the ability with that id, and
//    ignores an id it does not recognise.
//
// The thing to resist, and the thing UI.md asks you to write about: when a
// view needs something your engine does not expose, the fix is to expose it
// from the engine, not to reach around the port from the window.
// ===========================================================================
#include "student_adapter.h"

#include "dungeon_delve.h"

#include <algorithm>
#include <string>
#include <vector>

namespace dd::ui {

namespace {

class StudentPort final : public EnginePort {
public:
    StudentPort() = default;

    std::vector<AbilityView> abilities() const override
    {
        std::vector<AbilityView> out;
        const auto& registry = ability_registry();
        out.reserve(registry.size());
        for (const auto& [key, registered] : registry) {
            (void)key;
            out.push_back({registered.id, registered.ability->describe(),
                           registered.hostile});
        }
        std::sort(out.begin(), out.end(), [](const AbilityView& lhs,
                                             const AbilityView& rhs) {
            return lhs.id < rhs.id;
        });
        return out;
    }

    std::vector<UnitView> party() const override
    {
        std::vector<UnitView> out;
        for (const Hero* hero : engine_.party())
            out.push_back({hero->name, hero->hp, hero->max_hp});
        return out;
    }

    std::vector<UnitView> encounter() const override
    {
        std::vector<UnitView> out;
        for (const Monster* monster : engine_.encounter())
            out.push_back({monster->name, monster->hp, monster->max_hp});
        return out;
    }

    void perform(int ability_id) override
    {
        engine_.perform_ability(ability_id);
    }

    std::string status() const override
    {
        return engine_.status();
    }

private:
    GameSession engine_;
};

}  // namespace

std::unique_ptr<EnginePort> make_student_port()
{
    return std::make_unique<StudentPort>();
}

}  // namespace dd::ui
