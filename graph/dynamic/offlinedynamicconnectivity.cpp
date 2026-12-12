using namespace std;

#include "../../datastructure/unionfind/undoableunionfind.cpp"

#include "../../datastructure/container/hash_map.cpp"

struct OfflineDynamicConnectivity {
    struct EdgeRange {
        vector<pair<int, int>>::const_iterator first, last;
        auto begin() const { return first; }
        auto end() const { return last; }
        size_t size() const { return last - first; }
    };

    int n, q, sz;
    UndoableUnionFind uf;
    vector<size_t> offset;
    vector<pair<int, int>> events;
    vector<pair<pair<int, int>, pair<int, int>>> pend;

private:
    using EdgeKey = unsigned long long;
    struct Lifetime {
        int count = 0, start = 0;
        size_t index = 0;
    };
    HashMap<EdgeKey, Lifetime> active;
    vector<EdgeKey> active_keys;

    static EdgeKey key(int a, int b) {
        auto [u, v] = minmax(a, b);
        return (EdgeKey(u) << 32) | unsigned(v);
    }

    static pair<int, int> endpoints(EdgeKey k) {
        return {int(k >> 32), int(unsigned(k))};
    }

public:
    explicit OfflineDynamicConnectivity(int n, int q) : n(n), q(q), uf(n) {
        sz = 1;
        while (sz < q) sz <<= 1;
    }

    void insert(int t, int a, int b) {
        EdgeKey k = key(a, b);
        auto &state = active[k];
        if (state.count++ == 0) {
            state.start = t;
            state.index = active_keys.size();
            active_keys.push_back(k);
        }
    }

    void erase(int t, int a, int b) {
        EdgeKey k = key(a, b);
        auto it = active.find(k);
        if (--it->count == 0) {
            pend.emplace_back(make_pair(it->start, t), endpoints(k));
            if (it->index + 1 != active_keys.size()) {
                EdgeKey last = active_keys.back();
                active_keys[it->index] = last;
                active.find(last)->index = it->index;
            }
            active_keys.pop_back();
            active.erase(k);
        }
    }

    void build() {
        vector<pair<EdgeKey, int>> open_edges;
        open_edges.reserve(active_keys.size());
        for (EdgeKey k : active_keys) open_edges.emplace_back(k, active.find(k)->start);
        if (!is_sorted(open_edges.begin(), open_edges.end()))
            sort(open_edges.begin(), open_edges.end());

        auto enumerate = [&](auto visit) {
            auto add = [&](int l, int r, const pair<int, int> &e) {
                for (l += sz, r += sz; l < r; l >>= 1, r >>= 1) {
                    if (l & 1) visit(l++, e);
                    if (r & 1) visit(--r, e);
                }
            };
            for (auto &&[range, e] : pend) add(range.first, range.second, e);
            for (auto [k, start] : open_edges) add(start, q, endpoints(k));
        };
        offset.assign(2 * sz + 1, 0);
        enumerate([&](int k, const auto &) { ++offset[k + 1]; });
        for (size_t i = 1; i < offset.size(); ++i) offset[i] += offset[i - 1];
        events.resize(offset.back());
        auto cursor = offset;
        enumerate([&](int k, const auto &e) { events[cursor[k]++] = e; });
    }

    template <class Enter, class Leave, class Leaf>
    void dfs(const Enter &enter, const Leave &leave, const Leaf &leaf, int k = 1) {
        EdgeRange edges{events.cbegin() + offset[k], events.cbegin() + offset[k + 1]};
        enter(k, edges);
        if (k < sz) {
            dfs(enter, leave, leaf, k << 1);
            dfs(enter, leave, leaf, k << 1 | 1);
        } else if (k - sz < q) {
            leaf(k - sz);
        }
        leave(k, edges);
    }

    template <class F>
    void run(const F &f) {
        dfs(
            [&](int, const EdgeRange &edges) {
                for (auto &&[u, v] : edges) uf.unite(u, v);
            },
            [&](int, const EdgeRange &edges) {
                for (size_t i = 0; i < edges.size(); ++i) uf.undo();
            },
            [&](int t) {
                if constexpr (is_invocable_v<F, int, UndoableUnionFind &>) {
                    f(t, uf);
                } else {
                    f(t);
                }
            }
        );
    }
};

/**
 * @brief Offline Dynamic Connectivity
 */
