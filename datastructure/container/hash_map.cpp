#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_HASH_MAP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_HASH_MAP_CPP

template<class Key, class Val>
class HashMap {
    struct Entry {
        std::uint64_t hash;
        Key key;
        Val value{};

        Entry(std::uint64_t hash, Key &&key) : hash(hash), key(std::move(key)) {}
    };
    static_assert(std::is_nothrow_move_constructible_v<Entry>);
    using Table = std::vector<std::optional<Entry>>;
    Table slots;
    std::size_t count = 0;

    static std::uint64_t hash_key(const Key &key) {
        static const std::uint64_t seed = std::chrono::steady_clock::now().time_since_epoch().count();
        std::uint64_t x = std::uint64_t(std::hash<Key>{}(key)) + seed + 0x9e3779b97f4a7c15ULL;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        return x ^ (x >> 31);
    }

    std::size_t locate(const Key &key, std::uint64_t hash) const {
        std::size_t mask = slots.size() - 1, i = hash & mask;
        while (slots[i] && !(slots[i]->hash == hash && slots[i]->key == key))
            i = (i + 1) & mask;
        return i;
    }

    static std::size_t vacant(const Table &table, std::uint64_t hash) {
        std::size_t mask = table.size() - 1, i = hash & mask;
        while (table[i]) i = (i + 1) & mask;
        return i;
    }

    void swap(HashMap &other) {
        slots.swap(other.slots);
        std::swap(count, other.count);
    }

public:
    HashMap() : slots(8) {}
    HashMap(const HashMap &) = default;
    HashMap(HashMap &&other) : HashMap() { swap(other); }
    HashMap &operator=(HashMap other) {
        swap(other);
        return *this;
    }

    std::size_t size() const { return count; }

    void reserve(std::size_t n) {
        if (n <= slots.size() / 2) return;
        std::size_t capacity = slots.size();
        while (capacity / 2 < n) {
            if (capacity > slots.max_size() / 2) throw std::length_error("HashMap::reserve");
            capacity *= 2;
        }
        Table next(capacity);
        for (auto &entry : slots) {
            if (entry) next[vacant(next, entry->hash)].emplace(std::move(*entry));
        }
        slots.swap(next);
    }

    Val &operator[](Key key) {
        auto hash = hash_key(key);
        std::size_t i = locate(key, hash);
        if (!slots[i]) {
            if (count == slots.size() / 2) {
                reserve(count + 1);
                i = vacant(slots, hash);
            }
            slots[i].emplace(hash, std::move(key));
            ++count;
        }
        return slots[i]->value;
    }

    const Val *find(const Key &key) const {
        const auto &entry = slots[locate(key, hash_key(key))];
        return entry ? std::addressof(entry->value) : nullptr;
    }

    Val *find(const Key &key) {
        return const_cast<Val *>(std::as_const(*this).find(key));
    }

    bool contains(const Key &key) const { return find(key) != nullptr; }

    bool erase(const Key &key) {
        std::size_t hole = locate(key, hash_key(key));
        if (!slots[hole]) return false;
        slots[hole].reset();
        std::size_t mask = slots.size() - 1;
        for (std::size_t i = (hole + 1) & mask; slots[i]; i = (i + 1) & mask) {
            std::size_t home = slots[i]->hash & mask;
            if (((hole - home) & mask) < ((i - home) & mask)) {
                slots[hole].emplace(std::move(*slots[i]));
                slots[i].reset();
                hole = i;
            }
        }
        --count;
        return true;
    }

    void clear() {
        for (auto &entry : slots) entry.reset();
        count = 0;
    }
};

#endif

/**
 * @brief オープンアドレス法のハッシュマップ
 */
