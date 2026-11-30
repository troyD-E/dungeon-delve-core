# Week 05: Container Choices

## Access Patterns

| Data | Container | Access pattern and reason |
|:--|:--|:--|
| Party roster | `std::vector<const Entity*>` | The party is small, appended to, and traversed for display. Contiguous storage makes iteration direct and inexpensive. Name and HP views are sorted copies, so neither view changes roster order. |
| Bestiary | `Registry<MonsterPtr>` backed by `std::map<std::string, T>` | The engine repeatedly looks up a prototype by species. A keyed lookup is `O(log n)` instead of scanning every prototype; map iteration is `O(n)`. |
| Encountered species | `std::set<std::string>` | Membership and insertion are the operations needed, and duplicates must collapse to one species. Both operations are `O(log n)`. |
| General pool | `Pool<T>` backed by `std::vector<T>` | Waves and loot records are appended and traversed, with indexed access where needed. Append is amortized `O(1)`, indexed access is `O(1)`, and traversal is `O(n)`. |
| Loot value index | `Registry<int>` backed by `std::map` | `loot_value_of` finds a value by item name, so it uses keyed lookup rather than scanning the raw table. |
| Legacy loot storage | Existing C arrays plus `LegacyLootBridge` | The hand-edited arrays remain the legacy source. The bridge imports records into `Pool<LootEntry>` and exports to caller-owned raw arrays without replacing or freeing the original arrays. |

The roster's name comparator is a free function passed as a function pointer. `ByHP` is a function object, and the third roster view uses a lambda comparing strength. The two primary views are name order and descending HP order.

`Registry<T>` is used for `MonsterPtr` in the bestiary and `int` in the loot index. `Pool<T>` is used for `MonsterPtr` waves and `LootEntry` records. The Build 5 test exercises lookup and iteration for the registry, traversal and round-trip access for the pool, and duplicate absorption by the species set.

## Discussion 5 Measurements

These are the medians printed by `container_benchmark` on this workspace: 100,000 integer keys, three trials, successful lookups in ascending order, with all correctness checks passing. The run used the existing `course-debug` build with sanitizers enabled; these numbers are measurements from that configuration, not optimized production timings. Insertion includes node allocation for `std::list`, `std::set`, and `std::map`; vector reservation happens before the insertion timer.

| Container | Insert (ms) | Find (ms) | Iterate (ms) |
|:--|--:|--:|--:|
| `std::vector` | 1.035 | 12085.939 | 0.143 |
| `std::list` | 8.187 | 45245.637 | 0.750 |
| `std::set` | 48.204 | 28.182 | 2.211 |
| `std::map` | 56.213 | 26.984 | 1.599 |

The measurements did not change the choices. They show the access-pattern tradeoff: vector traversal and insertion are inexpensive, but repeated linear searches are costly; tree-based containers pay more during insertion and iteration to provide much faster keyed or membership lookup. The bestiary and loot index need lookup by key, while roster and wave operations are dominated by traversal.

## Revisit At Larger Scale

I would revisit the vector-backed roster if it grew by a factor of 1,000 and the application frequently requested several sorted views. Each view copies and sorts the roster in `O(n log n)`. I would first measure the real request frequency; if it justified the added update complexity, I would cache or maintain the required ordered views while retaining a vector as the canonical roster.
