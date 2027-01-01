#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_CONTAINER_HASH_MAP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_CONTAINER_HASH_MAP_CPP

#if defined(__GNUC__) || defined(__clang__)
#define FIRIEXP_HASH_INLINE __attribute__((always_inline))
#else
#define FIRIEXP_HASH_INLINE
#endif

template<class Key, class Val>
class HashMap {
    using U = std::uint64_t;
    using Size = std::size_t;
    using Id = std::uint32_t;
    static constexpr Id missing = std::numeric_limits<Id>::max();
    static constexpr U ones = 0x0101010101010101ULL;
    static constexpr U full = ones * 128;

    struct Value {
        Key key;
        Val value{};

        template<class K>
        Value(Id, K &&k) : key(std::forward<K>(k)) {}
    };
    struct Cached : Value {
        Id hash;

        template<class K>
        Cached(Id h, K &&k) : Value(h, std::forward<K>(k)), hash(h) {}
    };
    static constexpr bool direct_hash = std::is_integral_v<Key> && sizeof(Key) <= sizeof(U);
    using Entry = std::conditional_t<direct_hash, Value, Cached>;
    static_assert(std::is_nothrow_move_constructible_v<Entry>);

    struct Group {
        U tags = 0;
        Id ids[8]{};

        void put(Size slot, Id h, Id index) {
            ids[slot] = index;
            tags |= tag(h) << (slot * 8);
        }
        void reset(Size slot) { tags &= ~(U(255) << (slot * 8)); }
    };
    struct Match {
        Size pos;
        Id index;
    };

    std::vector<Group> groups;
    std::vector<Entry> data;

    static U initial_seed() {
        static const U seed = [] {
            U z = U(std::chrono::steady_clock::now().time_since_epoch().count()) + 0x9e3779b97f4a7c15ULL;
            z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
            z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
            return (z ^ (z >> 31)) | 1;
        }();
        return seed;
    }

    const U salt = initial_seed();

    Id hash_key(const Key &key) const {
        U x;
        if constexpr (direct_hash) x = U(key);
        else x = std::hash<Key>{}(key);
        return Id(((x ^ (x >> 32)) * salt) >> 32);
    }

    Id hash_id(Id i) const {
        if constexpr (direct_hash) return hash_key(data[i].key);
        else return data[i].hash;
    }

    static Size first(U mask) {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_ctzll(mask) >> 3;
#else
        Size i = 0;
        while (!(mask & 255)) mask >>= 8, ++i;
        return i;
#endif
    }

    static U tag(Id h) { return (h & 127) | 128; }
    static Size home(Id h, Size n) { return U(h) * n >> 32; }
    static Size limit(Size n) { return n / 5 * 32; }

    template<class Equal>
    FIRIEXP_HASH_INLINE Match probe(Id h, Equal matches) const {
        Size b = home(h, groups.size());
        U target = tag(h) * ones;
        for (;;) {
            const auto &g = groups[b];
            U x = g.tags ^ target;
            for (U m = (x - ones) & ~x & full; m; m &= m - 1) {
                Size j = first(m);
                Id i = g.ids[j];
                if (matches(i)) return {b * 8 + j, i};
            }
            if (U free = ~g.tags & full) return {b * 8 + first(free), missing};
            if (++b == groups.size()) b = 0;
        }
    }

    FIRIEXP_HASH_INLINE Match locate(Id h, const Key &key) const {
        return probe(h, [&](Id i) { return data[i].key == key; });
    }

    static Size vacant(const std::vector<Group> &table, Id h) {
        Size b = home(h, table.size());
        while (!(~table[b].tags & full)) {
            if (++b == table.size()) b = 0;
        }
        return b * 8 + first(~table[b].tags & full);
    }

    template<class K>
    Val &insert_missing(Size pos, Id h, K &&key) {
        if (size() == limit(groups.size())) {
            Entry tmp(h, std::forward<K>(key));
            reserve(size() + 1);
            pos = vacant(groups, h);
            data.push_back(std::move(tmp));
        } else {
            data.emplace_back(h, std::forward<K>(key));
        }
        groups[pos / 8].put(pos % 8, h, Id(size() - 1));
        return data.back().value;
    }

    template<class K>
    FIRIEXP_HASH_INLINE Val &get_or_insert(K &&key) {
        Id h = hash_key(key);
        auto [pos, index] = locate(h, key);
        if (index == missing) return insert_missing(pos, h, std::forward<K>(key));
        return data[index].value;
    }

public:
    HashMap() : groups(5) { data.reserve(limit(groups.size())); }
    HashMap(const HashMap &other) : groups(other.groups) {
        data.reserve(limit(groups.size()));
        for (const auto &e : other.data) data.push_back(e);
    }
    HashMap(HashMap &&other) : HashMap() {
        groups.swap(other.groups);
        data.swap(other.data);
    }
    HashMap &operator=(HashMap other) {
        groups.swap(other.groups);
        data.swap(other.data);
        return *this;
    }

    Size size() const { return data.size(); }
    bool empty() const { return data.empty(); }

    void reserve(Size n) {
        Size sz = groups.size();
        if (n <= limit(sz)) return;
        if (n > (U(1) << 31) || n > data.max_size()) throw std::length_error("HashMap::reserve");
        while (limit(sz) < n) sz *= 2;
        std::vector<Group> next(sz);
        for (Id i = 0; i < size(); ++i) {
            Id h = hash_id(i);
            Size pos = vacant(next, h);
            next[pos / 8].put(pos % 8, h, i);
        }
        data.reserve(limit(sz));
        groups.swap(next);
    }

    FIRIEXP_HASH_INLINE Val &operator[](const Key &key) { return get_or_insert(key); }
    FIRIEXP_HASH_INLINE Val &operator[](Key &&key) { return get_or_insert(std::move(key)); }

    template<class F>
    void for_each(F &&f) {
        for (auto &e : data) f(std::as_const(e.key), e.value);
    }

    template<class F>
    void for_each(F &&f) const {
        for (const auto &e : data) f(e.key, e.value);
    }

    FIRIEXP_HASH_INLINE const Val *find(const Key &key) const {
        Id i = locate(hash_key(key), key).index;
        return i == missing ? nullptr : std::addressof(data[i].value);
    }

    FIRIEXP_HASH_INLINE Val *find(const Key &key) {
        return const_cast<Val *>(std::as_const(*this).find(key));
    }

    bool contains(const Key &key) const { return find(key) != nullptr; }

    bool erase(const Key &key) {
        auto [hole, index] = locate(hash_key(key), key);
        if (index == missing) return false;
        Id last = Id(size() - 1);
        if (index != last) {
            Size pos = probe(hash_id(last), [&](Id i) { return i == last; }).pos;
            groups[pos / 8].ids[pos % 8] = index;
            Entry *p = std::addressof(data[index]);
            p->~Entry();
            ::new (p) Entry(std::move(data.back()));
        }
        data.pop_back();
        Size b = hole / 8;
        while ((groups[b].tags & full) == full) {
            if (++b == groups.size()) b = 0;
            for (U m = groups[b].tags & full; m; m &= m - 1) {
                Size j = first(m);
                Id i = groups[b].ids[j], h = hash_id(i);
                Size start = home(h, groups.size()), a = hole / 8;
                if ((a < start) ^ (b < start) ^ (a < b)) {
                    groups[a].reset(hole % 8);
                    groups[a].put(hole % 8, h, i);
                    hole = b * 8 + j;
                    break;
                }
            }
        }
        groups[hole / 8].reset(hole % 8);
        return true;
    }

    void clear() {
        for (auto &g : groups) g.tags = 0;
        data.clear();
    }
};

#undef FIRIEXP_HASH_INLINE
#endif

/**
 * @brief オープンアドレス法のハッシュマップ
 */
