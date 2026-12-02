# Concept Lab 6 — Two Traversals: adding it to the student repository

Unzip over your `dungeon-delve-core` working copy, commit, push. Students get it with one
`git pull`.

| | |
|:--|:--|
| `labs/week06_two_traversals/` | the lab |
| `CMakeLists.txt` | the root build file — replaces yours, no-op if already pushed |

## What the students get

| File | Role |
|:--|:--|
| `two_traversals.h` | supplied: `BestiaryNode`, the `Trail` sink, `DepthMeter`, `NodeStack` (accessors supplied, `push`/`pop` declared), tree builders, `TreeCase` |
| `traversals.cpp` | scaffold — 5 TODOs: `NodeStack::push`, `::pop`, `traverse_recursive`, `traverse_iterative` |
| `bestiary_tree.cpp` | supplied: five trees built by real BST insertion, `destroy_tree`, `tree_height`, the expected in-order strings |
| `two_traversals.cpp` | the driver; prints the measured-depth table |
| `tests.cpp` | 66 supplied checks |
| `README.md` | what to do |
| `ANALYSIS.md` | the graded write-up they fill in and submit |

## Targets

```
./build/course-debug/two_traversals
./build/course-debug/two_traversals_tests
```

## Verified before sending

Recompiled and run from these exact files: g++ 13 under `-Wall -Wextra -Wpedantic`, zero
warnings, driver exits 0. The tests fail **37 of 66** against the untouched scaffold and
all 66 pass against the reference solution, so they distinguish a finished lab from an
unstarted one.

## The standard-container ban is enforced by the compiler

`traversals.cpp` carries an `#error` guard on the standard library's internal include
macros for `<stack>`, `<vector>`, `<deque>`, `<list>` and `<array>`, in the libstdc++,
libc++ and MSVC spellings. A student who reaches for `<stack>` gets a compile error naming
the rule rather than a silent pass.

The guard carries a line telling a student on a different compiler to delete it and keep
the rule, so a false positive can never block the scaffold from building. If someone on a
different toolchain reports that, it is working as designed.

## What the tests check, and one thing they deliberately do not

`NodeStack` is tested alone first, including that `peak_depth()` does not fall on `pop()`.
Both walks are then compared against each other **and** against expected text supplied in
`bestiary_tree.cpp`, so two identically-wrong traversals still fail. Recursive peak depth
is pinned exactly on all five trees and cross-checked against `tree_height()`.

Iterative peaks are checked only relationally — non-zero on a non-empty tree, no greater
than the node count, and the flip that matters: iterative below recursive on the right
spine, and deeper on the left spine than the right. That is deliberate. Pinning exact
iterative numbers would fail a student who wrote a correct but non-standard iterative
in-order, such as a flag-based two-visit variant. If you would rather pin them to the
one-left-spine algorithm, test 5 is where to tighten it.

Measured depths from the reference solution:

| tree | nodes | height | recursive | iterative |
|:--|--:|--:|--:|--:|
| empty | 0 | 0 | 0 | 0 |
| single | 1 | 1 | 1 | 1 |
| balanced | 15 | 4 | 4 | 4 |
| degenerate (ascending) | 12 | 12 | **12** | **1** |
| descending (left spine) | 12 | 12 | **12** | **12** |

The last row is the point of the lab: same node count, same height, byte-identical
output, iterative cost 1 versus 12.

## A judgement call worth your review

The lab keys its BST on `threat`, a field `Monster` does not have — the engine has
`gold_drop`, `max_hp` and `ability_tag`. A fresh `BestiaryNode` struct in the engine's
field style was used instead of reusing `Monster`, to keep the lab standalone.
`ANALYSIS.md` Step 6 bridges to the real `build_bestiary()` and asks the student to judge
its insertion order, which is mostly ascending — so the engine's tree leans right. That is
answerable and makes the transfer to Build 6 concrete.

## The reference solution is not in here

It is in `IS_267_ConceptLab_Solutions_INSTRUCTOR_ONLY.zip`. Keep that off the student
remote and out of Canvas Files.
