/* ===========================================================================
   dungeon_delve.h

   Somebody finally pulled the declarations out of the .cpp so the tests would
   stop duplicating them. That is as far as it got.

   READ THIS BEFORE BUILD 1.

   The three aliases below -- MonsterPtr, HeroPtr, MerchantPtr -- are the
   ownership model of this entire engine, written down in three lines.

   Your Build 1 conversion happens HERE first. Change an alias to a smart
   pointer and the whole engine follows, including the tests. That is the
   point of putting them in one place.

   Do not change the function signatures to match a particular alias. They
   are written in terms of references and the aliases so that they keep
   compiling whichever way you take the ownership.
   =========================================================================== */

#ifndef DUNGEON_DELVE_H
#define DUNGEON_DELVE_H

#include <cstddef>
#include <algorithm>
#include <functional>
#include <iosfwd>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

template <typename T>
class Registry {
public:
    bool insert(std::string key, T value)
    {
        return entries_.emplace(std::move(key), std::move(value)).second;
    }

    T* find(std::string_view key)
    {
        const auto entry = entries_.find(key);
        return entry == entries_.end() ? nullptr : &entry->second;
    }

    const T* find(std::string_view key) const
    {
        const auto entry = entries_.find(key);
        return entry == entries_.end() ? nullptr : &entry->second;
    }

    std::size_t count(std::string_view key) const
    {
        return entries_.count(key);
    }

    std::size_t size() const { return entries_.size(); }
    bool empty() const { return entries_.empty(); }

    auto begin() { return entries_.begin(); }
    auto end() { return entries_.end(); }
    auto begin() const { return entries_.begin(); }
    auto end() const { return entries_.end(); }

private:
    std::map<std::string, T, std::less<>> entries_;
};

template <typename T>
class Pool {
public:
    using iterator = typename std::vector<T>::iterator;
    using const_iterator = typename std::vector<T>::const_iterator;

    void push_back(const T& value) { values_.push_back(value); }
    void push_back(T&& value) { values_.push_back(std::move(value)); }

    template <typename... Args>
    T& emplace_back(Args&&... args)
    {
        return values_.emplace_back(std::forward<Args>(args)...);
    }

    T& operator[](std::size_t index) { return values_[index]; }
    const T& operator[](std::size_t index) const { return values_[index]; }
    T& at(std::size_t index) { return values_.at(index); }
    const T& at(std::size_t index) const { return values_.at(index); }

    std::size_t size() const { return values_.size(); }
    std::size_t capacity() const { return values_.capacity(); }
    bool empty() const { return values_.empty(); }
    void reserve(std::size_t count) { values_.reserve(count); }

    iterator begin() { return values_.begin(); }
    iterator end() { return values_.end(); }
    const_iterator begin() const { return values_.begin(); }
    const_iterator end() const { return values_.end(); }

private:
    std::vector<T> values_;
};

class SpeciesTracker {
public:
    bool encounter(std::string_view species)
    {
        ++encounters_;
        return species_.emplace(species).second;
    }

    std::size_t size() const { return species_.size(); }
    std::size_t encounters() const { return encounters_; }
    std::size_t duplicates_absorbed() const
    {
        return encounters_ - species_.size();
    }

private:
    std::set<std::string, std::less<>> species_;
    std::size_t encounters_ = 0;
};

struct LootEntry {
    std::string name;
    int value = 0;
};

struct LegacyLootBridge {
    static int load(Pool<LootEntry>& out);
    static int load(const char* const* names, const int* values,
                    std::size_t count, Pool<LootEntry>& out);
    static int store(const Pool<LootEntry>& entries, const char** names,
                     int* values, std::size_t capacity);
};

class Coin {
public:
    Coin() = default;
    explicit Coin(int amount);

    int value() const;
    Coin& operator+=(const Coin& other);

private:
    int amount_ = 0;
};

Coin operator+(Coin lhs, const Coin& rhs);
std::ostream& operator<<(std::ostream& out, const Coin& coin);

class Dice {
public:
    Dice(int count, int sides);

    int count() const;
    int sides() const;
    int roll() const;

private:
    int count_;
    int sides_;
};

class Vec2 {
public:
    Vec2(double x, double y);

    double x() const;
    double y() const;
    Vec2& operator+=(const Vec2& other);
    Vec2& operator-=(const Vec2& other);

private:
    double x_;
    double y_;
};

Vec2 operator+(Vec2 lhs, const Vec2& rhs);
Vec2 operator-(Vec2 lhs, const Vec2& rhs);

class Damage {
public:
    Damage() = default;
    explicit Damage(int amount);

    int value() const;
    Damage& operator+=(const Damage& other);

private:
    int amount_ = 0;
};

Damage operator+(Damage lhs, const Damage& rhs);

class Purse {
public:
    Purse() = default;
    explicit Purse(const Coin& initial_total);

    const Coin& total() const;
    void deposit(const Coin& amount);
    bool spend(const Coin& amount);

private:
    Coin total_;
};

class Describable {
public:
    virtual ~Describable() = default;
    virtual void describe(std::ostream& out) const = 0;
};

struct AbilityContext;
struct AbilityResult {
    int amount;
    const char* sign;
    const char* unit;
};

class Ability {
public:
    virtual ~Ability() = default;

    virtual const char* describe() const = 0;
    virtual AbilityResult apply(AbilityContext& context) const = 0;
    virtual std::unique_ptr<Ability> clone() const = 0;
    virtual int initial_uses() const { return 0; }
};

struct AbilityRegistration {
    int id = 0;
    const Ability* ability = nullptr;
    bool hostile = false;
};

const Registry<AbilityRegistration>& ability_registry();

class Entity : public virtual Describable {
public:
    virtual ~Entity() = default;

    char name[32] = {};
};

class Combatant : public virtual Entity {
public:
    virtual ~Combatant() = default;

    int hp = 0;
    int max_hp = 0;
    int strength = 0;
    int armor = 0;
    int attack_dice = 2;
    int initiative = 0;

    virtual int take_damage(int incoming);
};

struct InventoryItem {
    int id = 0;
    int quantity = 0;
};

class InventoryList {
public:
    InventoryList() = default;
    ~InventoryList();

    InventoryList(const InventoryList&) = delete;
    InventoryList& operator=(const InventoryList&) = delete;
    InventoryList(InventoryList&&) = delete;
    InventoryList& operator=(InventoryList&&) = delete;

    // Items are prepended; duplicate IDs are allowed.
    void insert(InventoryItem item);
    bool remove(int id, InventoryItem* removed = nullptr);
    const InventoryItem* find(int id) const;
    void traverse(void (*visitor)(const InventoryItem&, void*),
                  void* context) const;
    std::size_t size() const { return size_; }
    bool empty() const { return head_ == nullptr; }
    void clear();

private:
    struct Node {
        InventoryItem item;
        Node* next;
    };

    Node* head_ = nullptr;
    std::size_t size_ = 0;
};

struct CombatAction {
    Combatant* target = nullptr; // Non-owning; the target must outlive this action.
    int previous_hp = 0;
};

class ActionStack {
public:
    ActionStack() = default;
    ~ActionStack();

    ActionStack(const ActionStack&) = delete;
    ActionStack& operator=(const ActionStack&) = delete;
    ActionStack(ActionStack&&) = delete;
    ActionStack& operator=(ActionStack&&) = delete;

    // Record the target's HP immediately before the action is applied.
    void push(Combatant& target, int previous_hp);
    bool pop(CombatAction& action);
    bool peek(CombatAction& action) const;
    std::size_t undo_last_n(std::size_t count);
    std::size_t size() const { return size_; }
    bool empty() const { return top_ == nullptr; }
    void clear();

private:
    struct Node {
        CombatAction action;
        Node* next;
    };

    Node* top_ = nullptr;
    std::size_t size_ = 0;
};

struct Turn {
    Combatant* combatant = nullptr; // Non-owning; the combatant must outlive this turn.
    int initiative = 0;
};

class TurnQueue {
public:
    TurnQueue() = default;
    ~TurnQueue();

    TurnQueue(const TurnQueue&) = delete;
    TurnQueue& operator=(const TurnQueue&) = delete;
    TurnQueue(TurnQueue&&) = delete;
    TurnQueue& operator=(TurnQueue&&) = delete;

    // Higher initiative runs first; equal initiatives retain enqueue order.
    void enqueue(Combatant& combatant, int initiative);
    bool dequeue(Turn& turn);
    bool front(Turn& turn) const;
    std::size_t size() const { return size_; }
    bool empty() const { return front_ == nullptr; }
    void clear();

private:
    struct Node {
        Turn turn;
        Node* next;
    };

    Node* front_ = nullptr;
    Node* rear_ = nullptr;
    std::size_t size_ = 0;
};

struct Skill {
    int id = 0;
    int rank = 0;
};

class SkillTree {
public:
    SkillTree() = default;
    ~SkillTree();

    SkillTree(const SkillTree&) = delete;
    SkillTree& operator=(const SkillTree&) = delete;
    SkillTree(SkillTree&&) = delete;
    SkillTree& operator=(SkillTree&&) = delete;

    // Skill IDs are unique; duplicate insertion is rejected.
    bool insert(Skill skill);
    const Skill* find(int id) const;
    void in_order_recursive(void (*visitor)(const Skill&, void*),
                            void* context) const;
    void in_order_iterative(void (*visitor)(const Skill&, void*),
                            void* context) const;
    std::size_t size() const { return size_; }
    bool empty() const { return root_ == nullptr; }
    void clear();

private:
    struct Node {
        Skill skill;
        Node* left;
        Node* right;
    };

    struct TraversalFrame;

    static void visit_recursive(const Node* node,
                                void (*visitor)(const Skill&, void*),
                                void* context);

    Node* root_ = nullptr;
    Node* rightmost_ = nullptr; // Non-owning pointer into the owned tree.
    std::size_t size_ = 0;
};

class Lootable : public virtual Entity {
public:
    virtual ~Lootable() = default;

    virtual Coin loot_value() const = 0;
};

/*
   Combatant and Lootable virtually inherit Entity. Monster inherits both
   mixins, so these paths form a diamond. Virtual inheritance makes them share
   one Entity, and therefore one Describable subobject.
*/

struct Hero : Combatant {
    Purse purse;
    int xp = 0;
    int level = 1;
    int potions = 0;
    std::vector<std::unique_ptr<Ability>> abilities;
    std::size_t next_ability = 0;

    void describe(std::ostream& out) const override;
};

struct Monster : Combatant, Lootable {
    char species[24] = {};
    Coin gold_drop;
    std::unique_ptr<Ability> ability;
    int is_dead = 0;
    int summon_budget = 0;

    int take_damage(int incoming) override;
    Coin loot_value() const override;
    void describe(std::ostream& out) const override;
};

struct Merchant : Lootable {
    Coin gold;
    int markup_percent = 0;
    int stock_tags[8] = {};
    int stock_count = 0;

    Coin loot_value() const override;
    void describe(std::ostream& out) const override;
};

class Roster {
public:
    /* The roster borrows entities; their owners must outlive the roster. */
    void add(const Entity& entity);
    void describe_all() const;

    template <typename Comparator>
    std::vector<const Entity*> sorted_by(Comparator comparator) const
    {
        std::vector<const Entity*> result = entities_;
        std::stable_sort(result.begin(), result.end(), comparator);
        return result;
    }

private:
    std::vector<const Entity*> entities_;
};

bool compare_entities_by_name(const Entity* lhs, const Entity* rhs);

struct ByHP {
    bool operator()(const Entity* lhs, const Entity* rhs) const;
};

class EncounterMath {
public:
    // The const& overloads avoid copying their input values and return a small
    // Damage value, which is normally elided. The out-parameter overload also
    // avoids input copies, but requires a caller-owned mutable result object;
    // it avoids returning a result value without providing a meaningful
    // performance benefit for this small type.
    static Damage resolve(const Dice& dice, int strength);
    static Damage resolve(const Damage& incoming, int armor);
    static void resolve(const Damage& incoming, int armor, Damage& result);
    static Damage resolve(const Hero& attacker, Monster& target);
    static Damage resolve(Monster& attacker, Hero& target);

private:
    // Static-only utility: all operations are stateless, so instances have no purpose.
    EncounterMath() = delete;
};

/* ---------------------------------------------------------------------------
   THE OWNERSHIP MODEL.

   These aliases express unique ownership throughout the engine.
   --------------------------------------------------------------------------- */

using MonsterPtr  = std::unique_ptr<Monster>;
using HeroPtr     = std::unique_ptr<Hero>;
using MerchantPtr = std::unique_ptr<Merchant>;

using Wave     = Pool<MonsterPtr>;
using Bestiary = Registry<MonsterPtr>;

struct AbilityContext {
    Combatant& actor;
    Combatant& target;
    Wave& wave;
    int verbose;
    int* summon_budget = nullptr;
    Monster* monster_actor = nullptr;
};

struct AbilityAction {
    const Ability* ability;
    AbilityContext context;
};

/* Produces a non-owning Monster* for observation without transferring ownership. */
inline Monster* raw(Monster* p)                            { return p; }
inline Monster* raw(const std::unique_ptr<Monster>& p)     { return p.get(); }

/* ---------------------------------------------------------------------------
   Named prototypes retained for existing monster construction call sites.
   These are polymorphic objects, not integer identifiers or dispatch tags.
   --------------------------------------------------------------------------- */

extern const Ability& ABIL_NONE;
extern const Ability& ABIL_CLEAVE;
extern const Ability& ABIL_BITE;
extern const Ability& ABIL_MEND;
extern const Ability& ABIL_HEX;
extern const Ability& ABIL_SUMMON;
extern const Ability& ABIL_GUARD;
extern const Ability& ABIL_RALLY;

/* ---------------------------------------------------------------------------
   The engine.
   --------------------------------------------------------------------------- */

/* Entity references in engine APIs are borrowed; ownership stays with the
   caller or the owning Wave/Bestiary. */

/* RNG -- deterministic for a given seed, so a bug you can reproduce once you
   can reproduce every time. */
void dd_seed(unsigned s);
int  dd_rand();
int  dd_rand_range(int lo, int hi);      /* inclusive on both ends */
int  roll_dice(int count, int sides);

/* Loot. The table is a raw C array; the content team edits it by hand. */
const char* loot_at(int i);
int         loot_count();
const char* roll_loot();
int         loot_value_of(const char* loot_name);

/* Construction. */
HeroPtr     make_hero(const char* name, int hp, int strength, int armor);
MonsterPtr  make_monster(const char* name, const char* species, int hp,
                         int strength, int armor, int gold_drop,
                         const Ability& ability);
MerchantPtr make_merchant(const char* name, int gold, int markup);

/* Damage. */
int compute_raw_damage(int strength, int dice_count, int dice_sides);
int apply_armor(int raw_damage, int armor);
int apply_damage_to_monster(Monster& m, int incoming);
int apply_damage_to_hero(Hero& h, int incoming);
int resolve_attack_on_monster(Hero& attacker, Monster& target);
int resolve_attack_on_hero(Monster& attacker, Hero& target);

/* Abilities. */
int resolve_ability(const Ability& ability, AbilityContext& context);

/* Bestiary. */
Bestiary   build_bestiary();
Monster*   find_in_bestiary(Bestiary& bestiary, const char* species); /* non-owning */
int        count_species_in_bestiary(Bestiary& bestiary, const char* species);
MonsterPtr spawn_from_bestiary(Bestiary& bestiary, const char* species);

/* Encounters. */
int  wave_is_cleared(Wave& wave);
int  living_in_wave(Wave& wave);
/* acted_names is borrowed when non-null; run_monster_round does not own it. */
int  run_monster_round(Wave& wave, Hero& hero, int verbose,
                       std::vector<std::string>* acted_names);
int  run_hero_round(Wave& wave, Hero& hero, int verbose);
int  run_encounter(Hero& hero, Wave& wave, int verbose);
Wave build_wave(Bestiary& bestiary, const char* a, const char* b, const char* c);

class GameSession {
public:
    GameSession();

    std::vector<const Hero*> party() const;
    std::vector<const Monster*> encounter() const;
    const std::string& status() const;
    void perform_ability(int ability_id);

private:
    Bestiary bestiary_;
    std::vector<HeroPtr> party_;
    Wave wave_;
    std::size_t active_hero_ = 0;
    int turns_taken_ = 0;
    std::string status_;
};

/* Progression and the merchant. */
int  xp_for_next_level(int level);
void check_level_up(Hero& h, int verbose);
int  merchant_price(Merchant& mer, int base_value);
void visit_merchant(Merchant& mer, Hero& hero, int verbose);
void quaff_potion(Hero& h, int verbose);

/* Save and load. Plain text, one field per line, order matters. */
int     save_hero(Hero& h, const char* path);
HeroPtr load_hero(const char* path);

/* Display. Printing is done wherever it is convenient. */
void print_banner();
void print_hero(Hero& h);
void print_wave(Wave& wave);
void print_bestiary(Bestiary& bestiary);
void print_loot_table();

/* The campaign. */
int run_campaign(int verbose);

#endif /* DUNGEON_DELVE_H */
