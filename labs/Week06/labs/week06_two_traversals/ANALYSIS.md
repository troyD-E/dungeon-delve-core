# Concept Lab 6 — Two Traversals, One Tree

**Name:** ___Troy ellison________________    **Date:** _12/2/2026 ___________

---

## Step 1 — Get both traversals working

**Test result:** 0 check(s) failed; all 66 supplied checks passed.

**Did the traversals produce byte-identical output on all five trees, including
the empty and single-node trees?** Yes.

---

## Step 2 — The measured table

Copied from the `two_traversals` driver's output:

| Tree | Nodes | Height | Recursive peak depth | Iterative peak depth |
|:--|--:|--:|--:|--:|
| empty | 0 | 0 | 0 | 0 |
| single | 1 | 1 | 1 | 1 |
| balanced | 15 | 4 | 4 | 4 |
| degenerate (ascending inserts) | 12 | 12 | 12 | 1 |
| descending (descending inserts) | 12 | 12 | 12 | 12 |

**Where the numbers come from**

- **Recursive:** `DepthMeter::peak`, updated by `meter.enter()` after the null
  check at line 124 of `traversals.cpp` and read by the driver. Line 128 calls
  `meter.leave()` to balance the depth on the way out.
- **Iterative:** `NodeStack::peak_depth()`, read by the driver. `NodeStack::push`
  increments `count_` and updates `peak_` at line 72 when the new depth is larger. The traversal calls `push()` at line 159; `pop()` does not lower the high-water mark.

---

## Step 3 — The two spines

**Which column changed, and by how much?**

The iterative column changed: its peak rose from 1 on the right spine to 12 on
the left spine, an increase of 11. The recursive peak was 12 on both.

**On the right spine (degenerate):**

The first node (threat 1, `bat`) is pushed; it has no left child, so it is popped
and visited immediately. The cursor moves right to threat 2 (`whelp`), which is
pushed and immediately popped. The same happens for threat 3 (`goblin`). The
stack never holds more than one node.

**On the left spine (descending):**

Starting at threat 12 (`ogre`), the traversal pushes it, then follows left and
pushes threat 11 (`brood`), then threat 10 (`packleader`). Only after reaching a
null left child can it pop and visit threat 10, followed by 11 and 12. It must
hold the full path of 12 nodes before reaching the first in-order visit.

---

## Step 4 — The two bounds

**What does the iterative traversal do when a tree needs more than 64 stack
entries?**

`NodeStack::push` refuses the push when full. `traverse_iterative` checks that
result and throws `std::overflow_error` rather than silently skipping a node or
returning a misleading traversal. The caller can catch the exception and choose
how to report or recover from the capacity limit. The traversal may already
have appended some output before the exception.

**What does the recursive traversal do when a tree is deeper than the call
stack?**

The process will typically fail with a stack-overflow fault or terminate. C++
does not provide a portable, reliable way for the caller to catch and recover
from native call-stack exhaustion. The program can avoid that risk by controlling
tree depth or using an iterative traversal.

**Which failure can the calling code handle?**

The explicit-stack limit is detectable: a failed push becomes an
`std::overflow_error`, which calling code can catch and handle. Native call-stack
exhaustion is generally not recoverable by the caller.

---

## Step 5 — The recommendation

**My recommendation:**

For a tree whose shape or future size is not guaranteed, I would ship the
iterative traversal. It makes auxiliary stack use explicit and reports when its
64-entry capacity is exceeded, instead of relying on an opaque process call
stack. It is not a universal depth win: on the left spine its measured peak is
equal to recursion's.

**The shape at which it flips:**

The advantage disappears on a **left spine**. On the ascending insertion right
spine, recursion peaks at 12 while iteration peaks at 1. On the descending insertion left spine, both peak at 12. So the measured depth result changes from a clear iterative advantage on the right spine to a tie on the left spine. It does not show recursion using a strictly lower peak on any supplied tree.

**The measured numbers either side of it:**

| Shape | Recursive peak | Iterative peak |
|:--|--:|--:|
| right spine (`degenerate`) | 12 | 1 |
| left spine (`descending`) | 12 | 12 |

---

## Step 6 — Build 6

The current repository does not match the premise that the engine bestiary is a
`std::vector` searched linearly: `Bestiary` is a `Registry`, and `Registry`
stores entries in `std::map`. The map keeps keys ordered and provides
logarithmic lookup; its internal shape is not determined by the order of the
`build_bestiary()` insertions. In the current implementation, ordered map
iteration already provides a sorted listing, so these node-based traversal
functions do not directly replace it.

If Build 6 instead creates an ordinary, unbalanced BST keyed by the species
strings and inserts the nine keys in `build_bestiary()`'s order
(`kobold`, `goblin`, `bat`, `adept`, `priest`, `warg`, `brood`, `ogre`,
`packleader`), that order creates a tree of height 4, not a spine. For that
assumption, both traversals would have a peak depth of 4. I would still favor the
iterative version if the tree may grow or become more skewed, because its
capacity failure is explicit; for a small, fixed tree of that shape, the depth
measurements show no stack-space advantage.

---

## What is being graded

| | |
|:--|:--|
| All checks in `two_traversals_tests` pass | yes — 66 passed |
| Byte-identical output on all five supplied trees | yes |
| Step 2 table copied from the program's measured output | yes |
| Iterative traversal uses the custom `NodeStack` | yes |
| Step 3 explains the spine difference node by node | yes |
| Step 5 names the shape where the depth advantage changes | yes — left spine |

