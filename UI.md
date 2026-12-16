# Build 07 — The Front End

The presentation/domain boundary is the `EnginePort` interface. The window receives only ability labels, party and encounter snapshots, status text, and ability IDs to perform. The adapter translates those plain values to and from the engine; turn resolution, ability targeting, and combat remain in `GameSession` and the engine library. The UI target depends on the engine, but the engine does not depend on Qt or the UI.

I was most tempted to choose targets and resolve abilities inside the button handler. That would have made the handler responsible for game rules and would have tied the view to engine types. Instead, the handler passes the selected ability ID through the port, `GameSession` resolves the turn, and the window refreshes from fresh snapshots.

## Engine-only verification

The engine-only preset disables the UI and still builds the engine, its tests, and the Build 07 port contract:

```text
$ cmake --preset engine-only
-- dungeon-delve: front end not built (DD_BUILD_UI=OFF)
-- Configuring done
-- Generating done

$ cmake --build --preset engine-only
[100%] Built target generic_side_by_side_tests

$ ctest --preset engine-only
Test project .../build/engine-only
    Start 1: encounter_resolves
1/7 Test #1: encounter_resolves ...............   Passed
    Start 2: loot_table_intact
2/7 Test #2: loot_table_intact ................   Passed
    Start 3: roster_survives_reallocation
3/7 Test #3: roster_survives_reallocation .....   Passed
    Start 4: build05_data_layer
4/7 Test #4: build05_data_layer ...............   Passed
    Start 5: two_traversals
5/7 Test #5: two_traversals ...................   Passed
    Start 6: build06_structures
6/7 Test #6: build06_structures ...............   Passed
    Start 7: build07_port_contract
7/7 Test #7: build07_port_contract ............   Passed

100% tests passed, 0 tests failed out of 7
```

Qt 6 Widgets is installed, and the supplied `dungeon_delve_ui` window builds and runs interactively. The window presents one current encounter, and ability buttons update the party and encounter snapshots after each turn. (Note im using a virtual linux enviorment through ubuntu and VS code)
