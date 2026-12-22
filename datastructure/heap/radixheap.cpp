#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_HEAP_RADIXHEAP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_HEAP_RADIXHEAP_CPP

template<class K, class V>
class RadixHeap {
    static_assert(is_integral_v<K> && !is_same_v<K, bool> && sizeof(K) <= 8);
    static constexpr unsigned bits = 4, radix = 1u << bits;
    static constexpr unsigned levels = (numeric_limits<K>::digits + bits - 1) / bits;
    static constexpr unsigned count = levels * radix;

    struct Entry {
        K key;
        V value;

        Entry(K x, const V &v) : key(x), value(v) {}
    };

    struct Bucket {
        vector<Entry> data;
        size_t pos = 0, scanned = 0;

        void scan() {
            size_t j = pos;
            K key = data[j].key;
            for (size_t i = scanned; i < data.size(); ++i) {
                if (data[i].key < key) {
                    j = i;
                    key = data[i].key;
                }
            }
            pos = j;
            scanned = data.size();
        }

        void pop_front() {
            if (++pos == data.size()) {
                data.clear();
            } else if (pos < data.size() - pos) {
                return;
            } else if constexpr (is_move_assignable_v<Entry>) {
                data.erase(data.begin(), data.begin() + pos);
            } else {
                vector<Entry> rest;
                rest.reserve(max<size_t>(8, data.size() - pos));
                for (size_t i = pos; i < data.size(); ++i) rest.push_back(data[i]);
                data.swap(rest);
            }
            pos = 0;
        }
    };

    array<vector<Bucket>, levels> groups;
    array<unsigned, levels> active{};
    K last = 0;
    size_t sz = 0;
    unsigned first = count;

    static unsigned index(K x, K base) {
        if (x == base) return 0;
        unsigned long long diff = static_cast<unsigned long long>(x) ^ base;
#if defined(__GNUC__) || defined(__clang__)
        unsigned high = numeric_limits<unsigned long long>::digits - 1 - __builtin_clzll(diff);
#else
        unsigned high = 0;
        while (diff >>= 1) ++high;
#endif
        unsigned level = high / bits;
        return level * radix + ((static_cast<unsigned long long>(x) >> (level * bits)) % radix);
    }

    Bucket &activate(unsigned i) {
        auto &g = groups[i / radix];
        if (g.empty()) g.resize(radix);
        active[i / radix] |= 1u << (i % radix);
        auto &b = g[i % radix];
        if (!b.data.capacity()) b.data.reserve(8);
        return b;
    }

    void select_minimum() {
        unsigned level = first / radix;
        while (!active[level]) ++level;
#if defined(__GNUC__) || defined(__clang__)
        unsigned digit = __builtin_ctz(active[level]);
#else
        unsigned digit = 0;
        while (!(active[level] >> digit & 1u)) ++digit;
#endif
        first = level * radix + digit;
        if (level) groups[level][digit].scan();
    }

    void redistribute(Bucket &b) {
        if (b.data.size() == 1) return;
        K key = last;
        if (first < radix || (b.pos == 0 && b.data.back().key == key &&
            all_of(b.data.begin(), b.data.end(), [&](const Entry &x) { return x.key == key; }))) {
            auto &front = activate(0);
            front.data.swap(b.data);
            front.pop_front();
            first = 0;
            return;
        }
        unsigned low = first;
        for (size_t i = 0; i < b.data.size(); ++i) {
            if (i == b.pos) continue;
            unsigned j = index(b.data[i].key, key);
            activate(j).data.push_back(b.data[i]);
            low = min(low, j);
        }
        first = low;
    }

public:
    void emplace(K x, const V &val) {
        assert(last <= x);
        unsigned i = index(x, last);
        auto &b = activate(i);
        b.data.emplace_back(x, val);
        first = min(i, first);
        if (i >= radix && i == first && x < b.data[b.pos].key) b.pos = b.data.size() - 1;
        ++sz;
    }

    pair<K, V> top() const {
        assert(sz);
        const auto &b = groups[first / radix][first % radix];
        const auto &e = b.data[b.pos];
        return {e.key, e.value};
    }

    void pop() {
        assert(sz);
        --sz;
        if (!first) {
            auto &front = groups[0][0];
            front.pop_front();
            if (!front.data.empty()) return;
            active[0] &= ~1u;
        } else {
            active[first / radix] &= ~(1u << (first % radix));
            auto &b = groups[first / radix][first % radix];
            last = b.data[b.pos].key;
            redistribute(b);
            b.data.clear();
            if (b.data.capacity() > 1024 + sz / levels) vector<Entry>().swap(b.data);
            b.scanned = b.pos = 0;
        }
        if (sz) select_minimum();
        else first = count;
    }

    size_t size() const { return sz; }
    bool empty() const { return !sz; }
};

#endif

/**
 * @brief Radix Heap
 */
