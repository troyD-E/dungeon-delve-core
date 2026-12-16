# Build 6: Structures by Hand

## Measurement method

The timings below are milliseconds per operation, reported as the median of five trials from `course-release` (optimized, sanitizers off). Each structure is populated before the timer starts. Repeated operations are normalized to a single call. full traversals, `clear`, and `undo_last_n(n)` are reported as one complete operation. The benchmark uses `steady_clock` and consumes results the correctness tests are run separately under AddressSanitizer and UndefinedBehaviorSanitizer.

The list lookup and removal search for an item at the tail. Queue enqueue inserts a below range initiative, so it scans to the end of the ordered queue. The balanced BST uses median first insertion. The degenerate BST uses ascending insertion and searches for its deepest key. BST traversals use the balanced tree at all three sizes because recursive traversal of a 100,000 node spine can exhaust the process call stack. Tree insertion timings are a batch of up to
128 keys interleaved into the existing median first tree, normalized per insert. Setup construction and automatic destructor cleanup occur outside timers, explicit `clear()` calls are timed separately.

`InventoryList` prepends items and permits duplicate IDs. `find` and `remove` act on the newest matching item. `ActionStack::push` records a combatant's pre-action HP, and undo restores those snapshots from newest to oldest. The
stack borrows its combatants, which must outlive the recorded actions.
`TurnQueue` orders higher initiatives first and preserves enqueue order for ties, monster rounds uses this queue as well.
`SkillTree` is keyed by skill ID and rejects duplicates. Its cached rightmost pointer speeds strictly increasing insertion but does not balance the tree or shorten searches.

## Predicted and measured costs

All measurements are in **ms/op**. `n` is the number of stored nodes before the operation, except `undo_last_n(n)`, which undoes all n stored actions. The `size` and `empty` measurements use a volatile benchmark sink to prevent the optimizer from removing repeated accessor calls and the sink overhead is included.

| Operation | Predicted | n=1k | n=10k | n=100k |
|---|---:|---:|---:|---:|
| `InventoryList::insert` | O(1) | 0.000013235 | 0.000013291 | 0.000013681 |
| `InventoryList::remove` (tail hit) | O(n) | 0.001253313 | 0.011697078 | 0.117822094 |
| `InventoryList::find` (tail hit) | O(n) | 0.001165187 | 0.011085766 | 0.121563578 |
| `InventoryList::traverse` | O(n) | 0.001500232 | 0.015186370 | 0.218050500 |
| `InventoryList::size` | O(1) | 0.000000304 | 0.000000304 | 0.000000308 |
| `InventoryList::empty` | O(1) | 0.000000308 | 0.000000309 | 0.000000313 |
| `InventoryList::clear` | O(n) | 0.012975000 | 0.133905000 | 1.344295000 |
| `ActionStack::push` | O(1) | 0.000018400 | 0.000014718 | 0.000014517 |
| `ActionStack::pop` | O(1) | 0.000013813 | 0.000013738 | 0.000014402 |
| `ActionStack::peek` | O(1) | 0.000002005 | 0.000002019 | 0.000002023 |
| `ActionStack::undo_last_n(n)` | O(n) | 0.012964000 | 0.134737000 | 1.364354000 |
| `ActionStack::size` | O(1) | 0.000000298 | 0.000000299 | 0.000000298 |
| `ActionStack::empty` | O(1) | 0.000000296 | 0.000000298 | 0.000000300 |
| `ActionStack::clear` | O(n) | 0.012724000 | 0.140707000 | 1.309239000 |
| `TurnQueue::enqueue` (low initiative) | O(n) | 0.001292297 | 0.012269875 | 0.116423797 |
| `TurnQueue::dequeue` | O(1) | 0.000013582 | 0.000013461 | 0.000015109 |
| `TurnQueue::front` | O(1) | 0.000001542 | 0.000001554 | 0.000001542 |
| `TurnQueue::size` | O(1) | 0.000000315 | 0.000000319 | 0.000000323 |
| `TurnQueue::empty` | O(1) | 0.000000320 | 0.000000322 | 0.000000332 |
| `TurnQueue::clear` | O(n) | 0.013847000 | 0.140036000 | 1.400813000 |
| `SkillTree::insert` (median-first tree) | O(log n) average; O(n) worst | 0.000025203 | 0.000051578 | 0.000284055 |
| `SkillTree::find` (balanced) | O(log n) average; O(n) worst | 0.000007242 | 0.000012016 | 0.000015066 |
| `SkillTree::find` (ascending-insert spine) | O(n) | 0.001699016 | 0.016886172 | 0.168470406 |
| `SkillTree::in_order_recursive` | O(n) | 0.002678795 | 0.027201750 | 0.303677500 |
| `SkillTree::in_order_iterative` | O(n) | 0.011306190 | 0.116802000 | 1.159183500 |
| `SkillTree::size` | O(1) | 0.000000293 | 0.000000296 | 0.000000300 |
| `SkillTree::empty` | O(1) | 0.000000293 | 0.000000294 | 0.000000297 |
| `SkillTree::clear` (ascending-insert spine) | O(n) | 0.011963000 | 0.133624000 | 1.487848000 |

Default construction is O(1). Each destructor calls its corresponding `clear()`, so destruction is O(n); `clear()` is the measured teardown operation. The tree's recursive and iterative traversal use O(h) auxiliary space, where h is tree height. The iterative traversal uses a hand written linked stack and frees its temporary frames even if its visitor throws.

## Where measurement and prediction differed

The `SkillTree::insert` timings grew more than the logarithmic comparison count alone predicts: about 25 ns at 1k, 52 ns at 10k, and 284 ns at 100k. Insertion also allocates a node, and the larger trees spread those nodes over more memory. Allocator work and cache misses become a larger part of each
operation. The input tree is median first, and the inserted keys are interleaved, so the tree remains reasonably shallow.The extra increase is a constant factor hardware and allocation effect, not evidence that the insert walk became linear.

The linear operations mostly scale with n, but not identically. List find, remove, and traversal are roughly proportional to the number of links visited, their 100k traversal is somewhat slower than a straight 100x extrapolation
from 1k. Pointer chasing becomes less cache-friendly as the working set grows. `clear()` and `undo_last_n(n)` also touch and free one separately allocated node per element, so allocator and memory-system effects contribute alongside
the O(n) node count. The initiative queue's low-priority enqueue scans the ordered list. its timings show the expected near-linear growth, with the largest sample again affected by cache behavior.

The balanced tree find measurements increase from about 7 ns to 15 ns across a 100x increase in n, consistent with logarithmic rather than linear growth.
On the other hand, a tree built in ascending order becomes a right spine. Finding its deepest key takes about 1.7 microseconds at 1k and 168 microseconds at 100k, approximately 100x slower as the node count grows 100x. The tree keeps a
rightmost pointer to make monotonic insertion efficient, but that does not shorten the search path.

The O(1) accessors remain flat across the sizes. Their sub-microsecond values are close to the timer and loop overhead, so the exact digits are less meaningful than the lack of growth. Stack push/pop, queue dequeue/front, and
list head insertion likewise remain effectively constant time.Differences of a few nanoseconds come from allocation, cache state, and measurement noise.

Both traversals are O(n), and their timings grow approximately linearly. The iterative version is consistently slower here because its explicit stack allocates and frees temporary linked frames, the recursive traversal uses the process call stack instead. That is a constant factor difference, not a Big-O disagreement. Small input sizes also make fixed timer and call overhead a larger fraction of the result, so their absolute timings should not be treated as portable benchmarks.

## Final-package review

These measurements and conclusions remain representative of the implemented
structures. Build 7 added a presentation port and session wrapper, but did not
change the measured structure implementations, so no complexity predictions
required revision for the final package.
