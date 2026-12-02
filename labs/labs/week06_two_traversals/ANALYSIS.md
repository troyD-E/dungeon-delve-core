# Concept Lab 6 — Two Traversals, One Tree

**Name:**  ___________________    **Date:** ____________

---

## Step 1 — Get both traversals working.

```bash
cmake --preset course-debug
cmake --build --preset course-debug
./build/course-debug/two_traversals
./build/course-debug/two_traversals_tests
```

Every check in `two_traversals_tests` must say `ok` before you fill in the
rest of this file.

**Test result:** ______ check(s) failed.

**Did your two traversals produce byte-identical output on all five trees,
including the empty tree and the single-node tree?**  yes / no

If no, stop here and fix it. Nothing below this line means anything until
the two walks agree, because the comparison you are about to make is
between two implementations of the *same* output.

---

## Step 2 — The measured table.

`./build/course-debug/two_traversals` prints this table. **Copy the numbers
it printed.** Every number in this table is a measurement — the recursive
column comes from `DepthMeter::peak`, the iterative column from
`NodeStack::peak_depth()`. There is nothing here to estimate, and a number
you reasoned out instead of reading off the program is the one thing this
lab will not accept.

| Tree | Nodes | Height | Recursive peak depth | Iterative peak depth |
|:--|--:|--:|--:|--:|
| empty | 0 | 0 | | |
| single | 1 | 1 | | |
| balanced | 15 | 4 | | |
| degenerate (ascending inserts) | 12 | 12 | | |
| descending (descending inserts) | 12 | 12 | | |

**Where did each number come from?** Name the member you read it off and the
line in `traversals.cpp` that maintains it.

*Recursive column:*

*Iterative column:*

---

## Step 3 — The two spines.

`degenerate` and `descending` have the same node count, the same height, and
byte-identical in-order output. One of your two columns is the same in both
rows and the other is not.

**Which column changed, and by how much?**

*My answer:*

**Why?** Walk through what your iterative traversal does to each spine, node
by node, for the first three nodes. Not "because of the shape" — say what
gets pushed and when it gets popped.

*On the right spine (degenerate):*

*On the left spine (descending):*

---

## Step 4 — The two bounds.

`NodeStack::capacity` is 64. That is a number somebody chose and wrote down.

**What does your iterative traversal do when a tree is deeper than 64?**

*My answer:*

**What does your recursive traversal do when a tree is deeper than the call
stack?** Do not test this on a lab machine. Say what the failure looks like,
and say what the program can do about it.

*My answer:*

**One of those two failures can be handled by the calling code and one
cannot. Which, and what does the caller get to do about it?**

*My answer:*

---

## Step 5 — The recommendation. This is the graded artifact.

**Which traversal would you ship in Build 6, and at what tree shape does
your answer change?**

Two things have to be in the answer, and a submission missing either one
loses those marks:

1. **The ship decision, with the cost that drives it.** Not "the iterative
   one is better." Name the number or the failure mode you are buying.
2. **The shape at which it flips, named specifically.** "Deep trees" is not
   an answer — both of your spines are equally deep and the iterative cost
   is not the same on them. Say which shape, and say what the measured
   numbers were on either side of the flip.

A submission claiming one traversal is better in every respect loses the
marks for this section. Each of them is cheaper than the other on one of
the five supplied trees, you have the numbers for all five, and you are
expected to be able to say where the line is.

*My recommendation:*

*The shape at which it flips:*

*The measured numbers either side of it:*

---

## Step 6 — Build 6.

**The bestiary in the engine is currently a `std::vector<MonsterPtr>` that
`find_in_bestiary()` searches linearly. Build 6 turns it into a tree.
Which of your two traversals goes into the engine, and does the tree the
engine builds have the shape that makes that the right choice?**

Look at `build_bestiary()` in `src/dungeon_delve.cpp`. The species go in in
a fixed order that somebody typed. Say whether that order produces a
balanced tree, a spine, or something in between — and what that means for
the traversal you just chose.

*My answer:*

---

## What is being graded

| | |
|:--|:--|
| All checks in `two_traversals_tests` pass | required |
| Byte-identical output on all five trees, empty and single-node included | required |
| Step 2 table filled in from the program's output, not reasoned out | required — measured, not estimated |
| The iterative traversal uses your `NodeStack`, no standard-library container | required |
| Step 3 explains the flip node by node | required |
| Step 5 names the shape at which the choice flips | **the graded artifact** — passing tests alone is not |

Submit this file, completed, as directed on the assignment page.
