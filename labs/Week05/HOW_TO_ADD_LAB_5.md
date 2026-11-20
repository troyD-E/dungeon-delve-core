# Concept Lab 5 — Generic Side by Side: adding it to the student repository

Unzip over your `dungeon-delve-core` working copy, then commit and push. Students get
it with one `git pull`.

| | |
|:--|:--|
| `labs/week05_generic_side_by_side/` | the lab |
| `CMakeLists.txt` | the root build file — replaces yours, no-op if already pushed |

## What the students get

| File | Role |
|:--|:--|
| `satchel.h` | scaffold — the `Satchel<T, Capacity>` class template, 4 TODOs |
| `legacy_loot.h` | supplied contract: the raw table declarations and `LegacyLootBridge` |
| `legacy_loot.cpp` | supplied above the line; 3 TODOs below it |
| `generic_side_by_side.cpp` | the driver |
| `tests.cpp` | 51 supplied checks |
| `README.md` | what to do |
| `ANALYSIS.md` | the graded write-up they fill in and submit |

## Targets

```
./build/course-debug/generic_side_by_side
./build/course-debug/generic_side_by_side_tests
```

## Verified before sending

Recompiled and run from these exact files: g++ 13 under `-Wall -Wextra -Wpedantic`,
zero warnings. The tests fail 31 of 51 against the untouched scaffold, so they can tell
a finished lab from an unstarted one. Against the reference solution all 51 pass.

## What the tests actually check

Both instantiations (`Satchel<std::string>` and `Satchel<int,12>`); order-preserving
`remove_at` on both sides, so the swap-with-last shortcut fails the order check; the raw
side's cleared tail; every refusal path; the `load`/`store` round trip byte-identical to
`LOOT_TABLE`.

Two checks are deliberately strict and worth knowing about before a student asks:

- `store`'s output must be **pointer-identical** to `satchel.at(i).c_str()`. Copying the
  right characters still fails.
- `LOOT_TABLE` must be preserved **by pointer value**, so rebuilding it from fresh
  allocations of the same text also fails.

## One marking item, not a test

The "without copying twice" requirement is machine-checked in the `store` direction by
that pointer-identity check. The `load` direction is **not** observable from outside the
function — `out.add(slots[i])` in a loop passes every test and copies twice.

That is handled by design rather than by a test: `add_slot()` is supplied as the
primitive and `add()` as the visibly-convenient two-copy version, the split is flagged in
both `README.md` and `legacy_loot.h`, and `ANALYSIS.md` Step 4 asks the student for the
line number. So check Step 4 when you mark; a green test run does not settle it.

Making it mechanical would mean a copy-counting probe type, which changes `load`'s
signature away from `std::string` and costs more clarity than it buys.

## The reference solution is not in here

It is in `IS_267_ConceptLab_Solutions_INSTRUCTOR_ONLY.zip`. Keep that off the student
remote and out of Canvas Files.
