#ifndef FIRIEXP_LIBRARY_GRAPH_INTERNAL_EDGE_TIMELINE_CPP
#define FIRIEXP_LIBRARY_GRAPH_INTERNAL_EDGE_TIMELINE_CPP

#include "../../datastructure/container/hash_map.cpp"
#include "../../util/internal/packed_radix.cpp"

namespace graph_detail {
struct EdgeTimeline {
    struct EdgeRange {
        vector<pair<int, int>>::const_iterator first, last;
        auto begin() const { return first; }
        auto end() const { return last; }
        size_t size() const { return last - first; }
    };

    int q, sz;
    vector<size_t> offset;
    vector<pair<int, int>> events;
    vector<pair<pair<int, int>, pair<int, int>>> pend;

private:
    using EdgeKey = unsigned long long;
    struct OpenEdge {
        EdgeKey key;
        int start, count;
    };
    HashMap<EdgeKey, size_t> index;
    vector<OpenEdge> active;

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
        assert(q >= 0);
        sz = 1;
        while (sz < q) sz <<= 1;
    }

    void insert(int t, int a, int b) {
        assert(0 <= t && t <= q);
        EdgeKey k = key(a, b);
        auto &pos = index[k];
        if (!pos) {
            active.push_back({k, t, 1});
            pos = active.size();
        } else ++active[pos - 1].count;
    }

    void erase(int t, int a, int b) {
        assert(0 <= t && t <= q);
        EdgeKey k = key(a, b);
        auto it = index.find(k);
        assert(it);
        size_t pos = *it;
        auto &e = active[pos - 1];
        if (--e.count) return;
        pend.emplace_back(make_pair(e.start, t), endpoints(k));
        if (pos != active.size()) {
            e = active.back();
            *index.find(e.key) = pos;
        }
        active.pop_back();
        index.erase(k);
    }

    void build(bool ordered) {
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

        auto enumerate = [&](auto visit) {
            auto add = [&](int l, int r, const pair<int, int> &e) {
                unsigned u = unsigned(sz) + l, v = unsigned(sz) + r;
                while (u < v && u + (u & -u) <= v) {
                    visit(u >> __builtin_ctz(u), e);
                    u += u & -u;
                }
                while (u < v) {
                    visit((v >> __builtin_ctz(v)) - 1, e);
                    v &= v - 1;
                }
            };
            for (auto &&[range, e] : pend) add(range.first, range.second, e);
            for (size_t i = 0; i < active.size(); ++i) {
                const auto &e = active[order.empty() ? i : uint32_t(order[i])];
                add(e.start, q, endpoints(e.key));
            }
        };
        offset.assign(2 * size_t(sz) + 2, 0);
        enumerate([&](int k, const auto &) { ++offset[k + 2]; });
        for (size_t i = 1; i < offset.size(); ++i) offset[i] += offset[i - 1];
        events.resize(offset.back());
        enumerate([&](int k, const auto &e) { events[offset[k + 1]++] = e; });
    }

    template <class Enter, class Leave, class Leaf>
    void dfs(const Enter &enter, const Leave &leave, const Leaf &leaf, int k = 1) {
        assert(1 <= k && size_t(k) < 2 * size_t(sz) && !offset.empty());
        auto edges = [&](int v) {
            return EdgeRange{events.cbegin() + offset[v], events.cbegin() + offset[v + 1]};
        };
        int v = k;
        for (;;) {
            auto range = edges(v);
            enter(v, range);
            if (v < sz) {
                v <<= 1;
                continue;
            }
            if (v - sz < q) leaf(v - sz);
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
