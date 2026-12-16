# Course Outcomes Evidence

Line ranges refer to the final tagged repository. The range end is inclusive.

| LO | Course outcome | Evidence |
|---:|---|---|
| 1 | Diagnose and repair correctness and memory defects | [TRIAGE.md](./TRIAGE.md), lines 1-57: armor, loot, reallocation, ownership, and design risks. [tests/regression.cpp](./tests/regression.cpp), lines 63-190: regressions. [CMakeLists.txt](./CMakeLists.txt), lines 156-163: test registration. |
| 2 | Use C++ value types, validation, and ownership-safe construction | [include/dungeon_delve.h](./include/dungeon_delve.h), lines 132-220: `Coin`, `Dice`, `Damage`, and `Purse`. [src/dungeon_delve.cpp](./src/dungeon_delve.cpp), lines 350-390: implementations. |
| 3 | Apply unique and borrowed ownership consistently | [include/dungeon_delve.h](./include/dungeon_delve.h), lines 503-510: aliases and borrowed APIs. [src/dungeon_delve.cpp](./src/dungeon_delve.cpp), lines 671-706: `make_unique` construction. |
| 4 | Model common behavior with inheritance and virtual polymorphism | [include/dungeon_delve.h](./include/dungeon_delve.h), lines 243-282: hierarchy. [src/dungeon_delve.cpp](./src/dungeon_delve.cpp), lines 404-465: implementations. [HIERARCHY.md](./HIERARCHY.md), lines 1-31. |
| 5 | Replace type tags and switches with polymorphic dispatch | [include/dungeon_delve.h](./include/dungeon_delve.h), lines 225-232: abstract ability interface. [src/dungeon_delve.cpp](./src/dungeon_delve.cpp), lines 865-999: concrete effects. [src/dungeon_delve.cpp](./src/dungeon_delve.cpp), lines 1021-1047: resolution. |
| 6 | Use standard containers and reusable data structures | [include/dungeon_delve.h](./include/dungeon_delve.h), lines 28-127: `Registry`, `Pool`, and `SpeciesTracker`. [src/dungeon_delve.cpp](./src/dungeon_delve.cpp), lines 1066-1127: bestiary lookup and waves. [CONTAINERS.md](./CONTAINERS.md), lines 1-38. |
| 7 | Implement and test generic traversals and ordered structures | [include/dungeon_delve.h](./include/dungeon_delve.h), lines 286-382: inventory, stack, queue, and tree. [tests/build06_structures.cpp](./tests/build06_structures.cpp), lines 54-180: tests. [CMakeLists.txt](./CMakeLists.txt), lines 168-172: registration. |
| 8 | Analyze complexity and defend container/algorithm choices | [COMPLEXITY.md](./COMPLEXITY.md), lines 1-62: costs and divergence. [src/complexity_benchmark.cpp](./src/complexity_benchmark.cpp), lines 1-360: benchmark. |
| 9 | Build an event-driven Qt GUI from registry and state data | [ui/MainWindow.cpp](./ui/MainWindow.cpp), lines 59-136: Qt views and connections. [ui/CMakeLists.txt](./ui/CMakeLists.txt), lines 1-47: GUI target. |
| 10 | Separate presentation from domain logic and prove standalone builds | [ui/dd_ui_port.h](./ui/dd_ui_port.h), lines 38-79: port contract. [ui/student_adapter.cpp](./ui/student_adapter.cpp), lines 55-96: translation. [src/dungeon_delve.cpp](./src/dungeon_delve.cpp), lines 1483-1575: domain session. [CMakePresets.json](./CMakePresets.json), lines 42-52: engine-only preset. [ui/tests/port_tests.cpp](./ui/tests/port_tests.cpp), lines 107-174: contract tests. |
