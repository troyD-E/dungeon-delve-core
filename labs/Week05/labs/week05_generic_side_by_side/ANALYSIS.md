# Concept Lab 5 — Generic and Non-Generic, Side by Side

**Name:**  Troy Ellison    **Date:** 11/20/2026

---

## Step 1 — Get both sides working.

```bash
cmake --preset course-debug
cmake --build --preset course-debug
./build/course-debug/generic_side_by_side
./build/course-debug/generic_side_by_side_tests
```

Every check in `generic_side_by_side_tests` must say `ok` before you fill in
the rest of this file. Record the line the test program prints last:

**Test result:** All checks passed.

**The two types I instantiated `Satchel<T>` for:**

| | Type | Where it is used |
|:--|:--|:--|
| 1 | `std::string` | `Satchel<std::string>` stores loot names and is used by the bridge. |
| 2 | `int` | `Satchel<int, 12>` stores loot values. |

A third instantiation earns nothing extra. Two is the criterion.

---

## Step 2 — What the template version made easier.

**This list may not be empty.** At least two entries, and every entry names
something concrete that you actually did or did not have to write.

Do not write "it's more reusable" or "it's type safe" and stop there. Those
are the headline, not the answer. The answer is the line of code you did not
have to write, or the mistake you could not have made.

Useful places to look:

- Compare the signature of `Satchel<T>::remove_at` with the signature of
  `raw_remove_at`. Count the arguments. Count the things that can be wrong.
- Count the validity checks at the top of each body.
- `Satchel<int, 12>` cost you how many additional lines of implementation?
- Which of the two could hold `Monster*` tomorrow without an edit?

| | What it made easier | The concrete evidence |
|:--|:--|:--|
| 1 | The container keeps its own count, so removal only needs an index. | `Satchel<T>::remove_at(int)` checks the index against `count_`; `raw_remove_at` must take both `slots` and a separate `count` pointer as well as the index. |
| 2 | I could reuse the same removal implementation for different element types. | `remove_at` works for both `Satchel<std::string>` and `Satchel<int, 12>` without a second implementation or type-specific conversion. |
| 3 | The capacity and slot storage stay connected to the container. | `std::array<T, Capacity>` and `count_` are members, and `add_slot()` refuses a full satchel; callers cannot accidentally pass a count that does not match a separate array. |

---

## Step 3 — What the raw version made easier.

**This list may not be empty either**, and this is the half that submissions
get wrong. A submission claiming the raw array was worse in every respect
loses the marks for this section. The raw table is still in the engine, it
is still there for reasons, and you are expected to be able to name them.

Look at:

- `print_loot_table()` indexes `LOOT_TABLE[i]` directly. What would the same
  line cost through a `Satchel`?
- The content team edits `LOOT_TABLE` in a text editor. What does the
  template version ask of them?
- How many bytes is `LOOT_TABLE`? How many is `Satchel<std::string>` holding
  the same twelve names? Count them — twelve `std::string` objects plus
  sixteen slots of capacity, against twelve pointers.
- Compile time, and what shows up in a debugger when you inspect each one.
- What happened to the error message the first time you got the template
  wrong? Paste the first line of it if you still have it.

| | What it made easier | The concrete evidence |
|:--|:--|:--|
| 1 | Existing code can access an entry directly with an index. | `print_loot_table()` uses `LOOT_TABLE[i]`; that does not need a container method call or an adapter. |
| 2 | The fixed content table is straightforward to edit and retain in its existing form. | The twelve entries are written directly as string literals in `LOOT_TABLE`; the content editor does not need to understand `Satchel<std::string>` or template instantiation. |
| 3 | The table of names has a compact, predictable pointer-array layout. | `LOOT_TABLE` itself occupies `12 * sizeof(const char*)` bytes (96 bytes with 8-byte pointers), whereas `Satchel<std::string>` embeds 16 `std::string` objects plus its count, string object size and character storage depend on the implementation. |

---

## Step 4 — The bridge.

**Where in your `load()` is the text copied, and how many times?** Name the
line. If it is copied twice, say so — an honest "my version copies twice,
here, and here is what it would take to fix it" scores above a claim that it
does not.

*My answer:*

In `LegacyLootBridge::load()` at line 111, the assignment `*slot = slots[i]` copies each entry's text directly into the string already in the satchel. It is one copy of the text into its final storage, I do not first make a temporary `std::string` and then pass it through `add()`.

**`store()` hands out pointers into the satchel's own strings. Name one way
a caller could get a dangling pointer out of that, and the rule that
prevents it.**

*My answer:*

A caller could keep a pointer returned by `store()` and then destroy or modify the corresponding string (or destroy the satchel); that pointer could then dangle. The caller must use those pointers only while the satchel and its strings remain alive and unchanged.

**The bridge is not allowed to touch `LOOT_TABLE`. If that constraint were
lifted — if you could rewrite the loot table into whatever shape you liked —
name one thing you would still not change, and why.**

*My answer:*

I would still keep a simple fixed table of string-literal pointers for this small, fixed loot list. It is compact, easy to edit, and lets existing code index the entries directly; replacing it with a container would add indirection without a need for runtime resizing here.

---

## Step 5 — The closing question.

**Build 5 adds `LegacyLootBridge` to the engine, against the same
unmodifiable loot table. Which of the two implementations in this lab is the
one you would actually put in Build 5, and what does the other one keep
doing after you ship it?**

The answer "the template one, it's better" earns nothing. Both are still in
the engine after Build 5; say which code calls which, and why that split is
the right one.

*My answer:*

I would use the template container for new code that owns a collection and needs ordered removal, because its storage, count, and capacity travel together and the implementation works for more than one type. `Satchel<T>::remove_at()` is called by code working with a `Satchel`; `raw_remove_at()` remains for legacy code operating on a raw working array. The existing engine callers that depend on `LOOT_TABLE[i]` can keep direct indexing. `LegacyLootBridge` is the boundary: new code can load the unchanged raw table into a `Satchel`, and can expose the satchel's existing string buffers back as pointers when needed.

---

## What is being graded

| | |
|:--|:--|
| All checks in `generic_side_by_side_tests` pass | required |
| `Satchel<T>` instantiated for two or more types | required |
| Step 2 list non-empty, with concrete evidence | required |
| Step 3 list non-empty, with concrete evidence | required — this is the one submissions skip |
| `LOOT_TABLE` unmodified, and not deleted | required — deleting it fails the lab |
| Steps 4 and 5 | **the graded artifact** — passing tests alone is not |

Submit this file, completed, as directed on the assignment page.
