#ifndef FIRIEXP_LIBRARY_GRAPH_INTERNAL_EDGE_TIMELINE_CPP
#define FIRIEXP_LIBRARY_GRAPH_INTERNAL_EDGE_TIMELINE_CPP

#include "../../util/internal/packed_radix.cpp"

namespace graph_detail {
struct EdgeTimeline {
    struct EdgeRange {
        struct Iterator {
            using iterator_category = forward_iterator_tag;
            using value_type = pair<int, int>;
            using pointer = const value_type *;
            using reference = const value_type &;
            using difference_type = ptrdiff_t;
            const pair<int, int> *pool;
            vector<unsigned>::const_iterator i;
            reference operator*() const { return pool[*i]; }
            pointer operator->() const { return &**this; }
            Iterator &operator++() { ++i; return *this; }
            Iterator operator++(int) { auto cur = *this; ++i; return cur; }
            bool operator==(const Iterator &other) const { return i == other.i; }
            bool operator!=(const Iterator &other) const { return i != other.i; }
        };
        const pair<int, int> *pool;
        vector<unsigned>::const_iterator first, last;
        Iterator begin() const { return {pool, first}; }
        Iterator end() const { return {pool, last}; }
        size_t size() const { return last - first; }
    };

    int q, sz;
    vector<unsigned> offset, events;
    vector<pair<int, int>> pool;
    vector<pair<pair<int, int>, pair<int, int>>> pend;

private:
    using EdgeKey = uint64_t;
    struct OpenEdge {
        EdgeKey key;
        int start, count;
        int next, prev;
    };
    vector<int> head;
    vector<OpenEdge> active;
    int bits = 0;
    EdgeKey salt = 1ULL | (EdgeKey(chrono::steady_clock::now().time_since_epoch().count())
                           * 0x9e3779b97f4a7c15ULL);

    int bucket(EdgeKey k) const {
        return (k * salt) >> (64 - bits);
    }

    int find(EdgeKey k) const {
        int p = head[bucket(k)];
        while (p >= 0 && active[p].key != k) p = active[p].next;
        return p;
    }

    int &link(int p) {
        return p < 0 ? head[-1 - p] : active[p].next;
    }

    void attach(int i) {
        auto &e = active[i];
        int b = bucket(e.key);
        e.prev = -1 - b;
        e.next = head[b];
        if (e.next >= 0) active[e.next].prev = i;
        head[b] = i;
    }

    void rehash(int lg) {
        bits = lg;
        head.assign(size_t(1) << bits, -1);
        for (int i = 0; i < int(active.size()); ++i) attach(i);
    }

    static int trailing(unsigned x) {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_ctz(x);
#else
        int s = 0;
        while (!(x & 1)) x >>= 1, ++s;
        return s;
#endif
    }

    static EdgeKey key(int a, int b) {
        assert(0 <= a && 0 <= b);
        auto [u, v] = minmax(a, b);
        return (EdgeKey(u) << 32) | unsigned(v);
    }

    static pair<int, int> endpoints(EdgeKey k) {
        return {int(k >> 32), int(unsigned(k))};
    }

public:
    explicit EdgeTimeline(int q) : q(q) {
        assert(0 <= q && q <= 1 << 30);
        rehash(4);
        sz = 1;
        while (sz < q) sz <<= 1;
    }

    void insert(int t, int a, int b) {
        assert(0 <= t && t <= q);
        EdgeKey k = key(a, b);
        int i = find(k);
        if (i != -1) {
            assert(active[i].count < INT32_MAX);
            ++active[i].count;
            return;
        }
        assert(active.size() < size_t(INT32_MAX));
        if (active.size() == head.size() && bits < 30) rehash(bits + 1);
        active.push_back({k, t, 1, 0, 0});
        attach(int(active.size()) - 1);
    }

    void erase(int t, int a, int b) {
        assert(0 <= t && t <= q);
        int i = find(key(a, b));
        assert(i >= 0);
        auto &e = active[i];
        if (--e.count) return;
        assert(e.start <= t);
        if (e.start < t) pend.emplace_back(make_pair(e.start, t), endpoints(e.key));
        link(e.prev) = e.next;
        if (e.next >= 0) active[e.next].prev = e.prev;
        if (i + 1 != int(active.size())) {
            e = active.back();
            link(e.prev) = i;
            if (e.next >= 0) active[e.next].prev = i;
        }
        active.pop_back();
    }

    void build(bool ordered) {
        if (active.size() <= head.size() / 4 && bits > 4) {
            active.shrink_to_fit();
            int lg = 4;
            while ((size_t(1) << lg) < active.size()) ++lg;
            vector<int>().swap(head);
            rehash(lg);
        }
        assert(pend.size() <= UINT32_MAX - active.size());
        vector<uint64_t> order;
        auto less = [](const OpenEdge &a, const OpenEdge &b) { return a.key < b.key; };
        if (ordered && !is_sorted(active.begin(), active.end(), less)) {
            vector<uint64_t> tmp;
            order.resize(active.size());
            for (size_t i = 0; i < active.size(); ++i) order[i] = (active[i].key << 32) | i;
            packed_radix_detail::sort_by_high_word(order, tmp);
            for (auto &k : order) {
                uint32_t i = k;
                k = (active[i].key & ~uint64_t(UINT32_MAX)) | i;
            }
            packed_radix_detail::sort_by_high_word(order, tmp);
        }

        auto enumerate = [&](bool save, auto visit) {
            unsigned index = 0;
            auto add = [&](int l, int r, const pair<int, int> &edge) {
                unsigned e = index++;
                if (save) pool[e] = edge;
                unsigned u = unsigned(sz) + l, v = unsigned(sz) + r;
                while (u < v && u + (u & -u) <= v) {
                    visit(u >> trailing(u), e);
                    u += u & -u;
                }
                while (u < v) {
                    visit((v >> trailing(v)) - 1, e);
                    v &= v - 1;
                }
            };
            for (auto &&[range, e] : pend) add(range.first, range.second, e);
            if (!save || order.empty()) {
                for (const auto &e : active) add(e.start, q, endpoints(e.key));
            } else {
                for (size_t i = 0; i < order.size(); ++i) {
#if defined(__GNUC__) || defined(__clang__)
                    if (i + 8 < order.size()) __builtin_prefetch(&active[uint32_t(order[i + 8])]);
#endif
                    const auto &e = active[uint32_t(order[i])];
                    add(e.start, q, endpoints(e.key));
                }
            }
        };
        pool.resize(pend.size() + active.size());
        offset.assign(2 * size_t(sz) + 2, 0);
        enumerate(false, [&](size_t k, unsigned) { ++offset[k + 2]; });
        for (size_t i = 1; i < offset.size(); ++i) {
            assert(offset[i] <= UINT32_MAX - offset[i - 1]);
            offset[i] += offset[i - 1];
        }
        events.resize(offset.back());
        enumerate(true, [&](size_t k, unsigned e) { events[offset[k + 1]++] = e; });
    }

    template <class Enter, class Leave, class Leaf>
    void dfs(const Enter &enter, const Leave &leave, const Leaf &leaf, int k = 1) {
        assert(1 <= k && size_t(k) < 2 * size_t(sz) && !offset.empty());
        auto base = events.cbegin();
        auto pool_ptr = pool.data();
        auto start = offset.data();
        auto edges = [&](size_t v) {
            return EdgeRange{pool_ptr, base + start[v], base + start[v + 1]};
        };
        const int first_leaf = sz, last = q;
        int v = k;
        for (;;) {
            auto range = edges(v);
            enter(v, range);
            if (v < first_leaf) {
                v <<= 1;
                continue;
            }
            if (v - first_leaf < last) leaf(v - first_leaf);
            for (;;) {
                leave(v, range);
                if (v == k) return;
                if (!(v & 1)) break;
                v >>= 1;
                range = edges(v);
            }
            ++v;
        }
    }
};
}

#endif

/**
 * @brief 動的グラフの辺の生存区間
 */
