# Build 7 — The Front End

Everything in this folder is supplied and works, except `student_adapter.cpp`,
which is yours.

## Install Qt 6

You need Qt 6.2 or newer with the Widgets module. Pick whichever line matches
your machine.

| Platform | Command |
|:--|:--|
| macOS (Intel or Apple Silicon) | `brew install qt@6` |
| Windows | `winget install Qt.Qt` or use the Qt Online Installer and tick **Qt 6.x → MSVC Desktop** |
| Ubuntu / WSL | `sudo apt install qt6-base-dev` |

On macOS, Homebrew keeps Qt out of the default search path, so tell CMake where
it is once:

```bash
cmake --preset course-debug -DCMAKE_PREFIX_PATH=$(brew --prefix qt@6)
```

On Windows with the Online Installer, point at the kit directory instead:

```
cmake --preset course-debug -DCMAKE_PREFIX_PATH=C:/Qt/6.7.2/msvc2019_64
```

**You are not blocked if Qt will not install.** Read the next section.

## The project builds without Qt

`ui/CMakeLists.txt` looks for Qt with `QUIET`, not `REQUIRED`. With no Qt
installed, you get:

```
-- dungeon-delve: Qt6 Widgets not found -- front end skipped.
--               The engine, its tests and port_tests still build.
```

The engine, the regression tests and `port_tests` all build and run anyway. So
you can do the engine-side two thirds of Build 7 — which is where most of the
marks are — before Qt is working, and most of `UI.md` too.

## What is in here

| File | |
|:--|:--|
| `dd_ui_port.h` | **Read this first.** The interface between engine and window. No Qt in it. Do not modify. |
| `student_adapter.cpp` | **The file you write.** Implements the port against your engine. |
| `student_adapter.h` | One function declaration. Supplied. |
| `MainWindow.h/.cpp` | The window. Buttons generated from your registry, two connections per button. Supplied. |
| `main.cpp` | Eleven lines. Supplied. |
| `tests/port_tests.cpp` | The contract, checked without a GUI. Supplied, do not modify. |

## The order to work in

**1. Run it before you change anything.**

```bash
cmake --preset course-debug && cmake --build --preset course-debug
./build/course-debug/dungeon_delve_ui
```

A window opens with an empty party and "no abilities registered". That is
correct for an unstarted build — you now know the window, the build and Qt all
work, so anything that breaks next is yours.

**2. Prove the engine stands alone.** This is the restriction on the build page
and the third paragraph of `UI.md`:

```bash
cmake --preset engine-only
cmake --build --preset engine-only
./build/engine-only/regression encounter_resolves
./build/engine-only/regression loot_table_intact
./build/engine-only/regression roster_survives_reallocation
./build/engine-only/port_tests
```

The `engine-only` preset sets `DD_BUILD_UI=OFF`, so the UI is excluded
entirely. **Paste that output into `UI.md`.**

**3. Make your registry enumerable.** The build page requires "ability buttons
generated from the ability registry — not hardcoded". If your Build 4 registry
cannot yet be walked from outside, that is the first thing to fix, in the
engine, not in the UI.

**4. Write `student_adapter.cpp`.** Five TODOs, in order.

**5. Check it against the contract.** Uncomment the block at the end of
`tests/port_tests.cpp` `main()` and rebuild. The same checks that pass for the
supplied stub must pass for your engine.

## Two requirements worth reading twice

**Buttons come from the registry.** `MainWindow.cpp` walks
`port_.abilities()`. The string `"Cleave"` appears in no UI file. Add a ninth
ability to your registry and a ninth button appears with no edit to any file in
this folder. `port_tests` catches the alternative: it adds an ability to the
stub registry and checks the list grows.

**One control, two handlers.** Each ability button is connected twice:

```cpp
connect(button, &QPushButton::clicked, this,
        [this, id]() { port_.perform(id); });   // do the thing
connect(button, &QPushButton::clicked, this,
        &MainWindow::refresh);                  // show the thing
```

Qt calls both from one `clicked()` signal, in connection order. Neither lambda
knows about the other, and `refresh()` has no idea which ability was pressed.
That separation is the point, and it is the mechanism Concept Lab 7 asks you to
demonstrate.

## Where the line is

`dd_ui_port.h` includes `<string>` and `<vector>` and nothing else. No Qt type
crosses it in either direction. The window cannot reach a `Monster`, cannot
call `resolve_ability`, cannot see your registry — it can ask four questions
and get plain values back.

When a view needs something your engine does not expose, expose it from the
engine. Do not reach around the port from the window. That temptation, and what
you did about it, is the second paragraph `UI.md` asks you for.

## Sanitizers

Not linked into the UI target, on purpose: ASan and LeakSanitizer report a lot
from inside Qt's own allocation and plugin loading that you did not cause and
cannot fix. Your engine is still built with sanitizers under `course-debug`,
and `engine-only` is where you run the clean instrumented tests.
