#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_CONTAINER_HASH_MAP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_CONTAINER_HASH_MAP_CPP

template<class Key, class Val>
class HashMap {
    struct Entry {
        std::uint64_t hash;
        Key key;
        Val value{};

        template<class K>
        Entry(std::uint64_t hash, K &&key) : hash(hash), key(std::forward<K>(key)) {}
    };
    static_assert(std::is_nothrow_move_constructible_v<Entry>);

    static constexpr bool compact = std::is_integral_v<Key> && std::is_scalar_v<Val> &&
                                    std::is_move_assignable_v<Key> && std::is_move_assignable_v<Val>;

    struct PackedSlot {
        Key key{};
        Val value{};

        explicit operator bool() const { return key != 0; }
        void emplace(std::uint64_t, Key k) { *this = {k, Val{}}; }
        void emplace(PackedSlot &&other) { *this = std::move(other); }
        void reset() { key = 0; }
    };

    using Slot = std::conditional_t<compact, PackedSlot, std::optional<Entry>>;
    using Table = std::vector<Slot>;
    Table slots;
    std::size_t count = 0;
    std::conditional_t<compact, std::optional<Val>, std::nullptr_t> zero{};

    template<class S>
    static auto &entry(S &slot) {
        if constexpr (compact) return slot;
        else return *slot;
    }

    static std::uint64_t initial_seed() {
        static const std::uint64_t seed = std::chrono::steady_clock::now().time_since_epoch().count();
        return seed + 0x9e3779b97f4a7c15ULL;
    }

    const std::uint64_t salt = initial_seed();

    std::uint64_t hash_key(const Key &key) const {
        std::uint64_t x = std::uint64_t(std::hash<Key>{}(key)) + salt;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        return x ^ (x >> 31);
    }

    std::uint64_t slot_hash(const Slot &slot) const {
        if constexpr (compact) return hash_key(slot.key);
        else return slot->hash;
    }

    std::size_t locate(const Key &key, std::uint64_t hash) const {
        std::size_t mask = slots.size() - 1, i = hash & mask;
        while (slots[i]) {
            if ((compact || slot_hash(slots[i]) == hash) && entry(slots[i]).key == key) break;
            i = (i + 1) & mask;
        }
        return i;
    }

    static std::size_t vacant(const Table &table, std::uint64_t hash) {
        std::size_t mask = table.size() - 1, i = hash & mask;
        while (table[i]) i = (i + 1) & mask;
        return i;
    }

    Table larger_table(std::size_t n) const {
        std::size_t capacity = slots.size();
        while (capacity / 2 < n) {
            if (capacity > slots.max_size() / 2) throw std::length_error("HashMap::reserve");
            capacity *= 2;
        }
        return Table(capacity);
    }

    void rehash(Table &next) {
        for (auto &slot : slots) {
            if (slot) next[vacant(next, slot_hash(slot))].emplace(std::move(entry(slot)));
        }
        slots.swap(next);
    }

    template<class K>
    Val &get_or_insert(K &&key) {
        if constexpr (compact) {
            if (key == 0) return zero ? *zero : zero.emplace();
        }
        auto hash = hash_key(key);
        std::size_t i = locate(key, hash);
        if (slots[i]) return entry(slots[i]).value;
        if (count == slots.size() / 2) {
            Table next = larger_table(count + 1);
            i = hash & (next.size() - 1);
            next[i].emplace(hash, std::forward<K>(key));
            rehash(next);
        } else {
            slots[i].emplace(hash, std::forward<K>(key));
        }
        ++count;
        return entry(slots[i]).value;
    }

    template<class Map, class F>
    static void visit(Map &map, F &f) {
        if constexpr (compact) {
            static constexpr Key k = 0;
            if (map.zero) f(k, *map.zero);
        }
        for (auto &slot : map.slots) {
            if (slot) f(std::as_const(entry(slot).key), entry(slot).value);
        }
    }

public:
    HashMap() : slots(8) {}
    HashMap(const HashMap &) = default;
    HashMap(HashMap &&other) : HashMap() {
        slots.swap(other.slots);
        count = std::exchange(other.count, 0);
        if constexpr (compact) zero = std::exchange(other.zero, std::nullopt);
    }
    HashMap &operator=(HashMap other) {
        slots.swap(other.slots);
        count = other.count;
        if constexpr (compact) zero = other.zero;
        return *this;
    }

    std::size_t size() const {
        if constexpr (compact) return count + zero.has_value();
        else return count;
    }
    bool empty() const { return size() == 0; }

    void reserve(std::size_t n) {
        if (n <= slots.size() / 2) return;
        Table next = larger_table(n);
        rehash(next);
    }

    Val &operator[](const Key &key) { return get_or_insert(key); }
    Val &operator[](Key &&key) { return get_or_insert(std::move(key)); }

    template<class F>
    void for_each(F &&f) { visit(*this, f); }

    template<class F>
    void for_each(F &&f) const { visit(*this, f); }

    const Val *find(const Key &key) const {
        if constexpr (compact) {
            if (key == 0) return zero ? std::addressof(*zero) : nullptr;
        }
        const auto &slot = slots[locate(key, hash_key(key))];
        return slot ? std::addressof(entry(slot).value) : nullptr;
    }

    Val *find(const Key &key) {
        return const_cast<Val *>(std::as_const(*this).find(key));
    }

    bool contains(const Key &key) const { return find(key) != nullptr; }

    bool erase(const Key &key) {
        if constexpr (compact) {
            if (key == 0) {
                bool present = zero.has_value();
                zero.reset();
                return present;
            }
        }
        std::size_t hole = locate(key, hash_key(key));
        if (!slots[hole]) return false;
        slots[hole].reset();
        std::size_t mask = slots.size() - 1;
        for (std::size_t i = (hole + 1) & mask; slots[i]; i = (i + 1) & mask) {
            std::size_t home = slot_hash(slots[i]) & mask;
            if (((hole - home) & mask) < ((i - home) & mask)) {
                slots[hole].emplace(std::move(entry(slots[i])));
                slots[i].reset();
                hole = i;
            }
        }
        --count;
        return true;
    }

    void clear() {
        if constexpr (compact) zero.reset();
        for (auto &entry : slots) entry.reset();
        count = 0;
    }
};

#endif

/**
 * @brief オープンアドレス法のハッシュマップ
 */
