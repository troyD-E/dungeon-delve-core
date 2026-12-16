// ===========================================================================
// dd_ui_port.h -- the line between presentation and domain
//
// SUPPLIED. Do not modify this file.
//
// This header is the whole architecture of Build 7 in thirty lines. Read it
// before you write any UI code.
//
// Notice what is NOT in here: no Qt, no widget, no window, no signal, no
// layout. It includes <string> and <vector> and nothing else. That is
// deliberate. The engine side of your program must be able to include this
// header, satisfy it, and be compiled, run and tested with no GUI toolkit
// installed on the machine at all -- which is exactly what the engine-only
// preset proves, and exactly what the restriction on the build page means:
//
//     "The engine library must build and pass its tests with the UI project
//      removed entirely."
//
// Notice also what the UI gets: plain value types and four questions. The
// window cannot reach into a Monster, cannot call resolve_ability, cannot see
// your registry. It can ask what abilities exist, ask what the party and the
// encounter look like, and ask for one ability to be performed. Everything
// else is yours, behind the line.
//
// YOUR JOB is to implement EnginePort for YOUR engine, in student_adapter.cpp.
// Your engine is not the one you were handed in Week 1 -- you have spent six
// weeks rebuilding it -- so no scaffold can know its types. This interface is
// the contract that makes the front end work against whatever you built.
// ===========================================================================
#ifndef DD_UI_PORT_H
#define DD_UI_PORT_H

#include <string>
#include <vector>

namespace dd::ui {

// One row in the party or encounter view.
struct UnitView {
    std::string name;
    int         hp = 0;
    int         max_hp = 0;

    // A view is a snapshot, not a handle. The UI must not hold one across a
    // turn; it asks again. That is what keeps the two sides independent.
};

// One button in the ability bar.
//
// The UI builds its buttons by walking whatever abilities() returns. It never
// writes the word "Cleave" anywhere. Add a ninth ability to your registry and
// a ninth button appears with no change to any UI file -- that is the
// requirement "ability buttons generated from the ability registry, not
// hardcoded", and port_tests.cpp checks it.
struct AbilityView {
    int         id = 0;       // whatever your registry uses to identify it
    std::string label;        // what the button says
    bool        hostile = false;
};

class EnginePort {
public:
    virtual ~EnginePort() = default;

    // The registry, enumerated. Order is yours; the UI preserves it.
    virtual std::vector<AbilityView> abilities() const = 0;

    // Current state. Called again after every turn -- the view refreshes from
    // state rather than tracking changes itself.
    virtual std::vector<UnitView> party() const = 0;
    virtual std::vector<UnitView> encounter() const = 0;

    // One engine turn. `ability_id` is an AbilityView::id this port handed
    // out. An id you do not recognise must be ignored, not asserted on: the
    // UI is not a trusted caller.
    virtual void perform(int ability_id) = 0;

    // Optional one-line status for the UI to display. Default: nothing.
    virtual std::string status() const { return {}; }
};

}  // namespace dd::ui

#endif  // DD_UI_PORT_H
