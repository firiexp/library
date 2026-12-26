#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_UNDOABLE_WEIGHTED_UNIONFIND_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_UNDOABLE_WEIGHTED_UNIONFIND_CPP

template<class G>
class UndoableWeightedUnionFind {
    using T = typename G::T;
    struct Change {
        int state, vertex, old_parent;
    };

    vector<int> parent, bad;
    vector<T> weight;
    vector<Change> history;
    int total_bad = 0, state = 0, snap = 0;
    int components;

    pair<int, T> root_weight(int v) const {
        assert(0 <= v && v < int(parent.size()));
        if (parent[v] < 0) return {v, G::e()};
        T result = weight[v];
        v = parent[v];
        while (parent[v] >= 0) {
            result = G::op(weight[v], result);
            v = parent[v];
        }
        return {v, result};
    }

    void restore() {
        auto c = history.back();
        history.pop_back();
        int v = c.vertex;
        if (!c.old_parent) {
            bad[v] = 0;
            --total_bad;
            return;
        }
        int p = parent[v];
        parent[p] -= c.old_parent;
        parent[v] = c.old_parent;
        bad[p] -= bad[v];
        ++components;
    }

public:
    struct ConstraintResult {
        bool ok, merged;
        explicit operator bool() const { return ok; }
    };

    explicit UndoableWeightedUnionFind(int n) : components(n) {
        assert(n >= 0);
        parent.assign(n, -1);
        bad.assign(n, 0);
        weight.assign(n, G::e());
        history.reserve(n);
    }

    int root(int v) const {
        assert(0 <= v && v < int(parent.size()));
        while (parent[v] >= 0) v = parent[v];
        return v;
    }

    bool same(int a, int b) const { return root(a) == root(b); }
    int count() const { return components; }
    int size(int v) const { return -parent[root(v)]; }
    bool consistent() const { return total_bad == 0; }
    bool consistent(int v) const { return bad[root(v)] == 0; }

    optional<T> try_diff(int a, int b) const {
        auto [ra, wa] = root_weight(a);
        auto [rb, wb] = root_weight(b);
        if (ra != rb || bad[ra]) return nullopt;
        if (ra == a) return wb;
        return G::op(G::inv(wa), wb);
    }

    T diff(int a, int b) const {
        auto d = try_diff(a, b);
        assert(d);
        return *d;
    }

    ConstraintResult unite(int a, int b, const T &w) {
        assert(state < numeric_limits<int>::max());
        auto [ra, wa] = root_weight(a);
        auto [rb, wb] = root_weight(b);
        T delta = ra == a ? w : G::op(wa, w);
        ++state;
        if (ra == rb) {
            bool ok = delta == wb;
            if (!ok && !bad[ra]) {
                history.push_back({state, ra, 0});
                bad[ra] = 1;
                ++total_bad;
            }
            return {ok, false};
        }
        if (rb != b) delta = G::op(delta, G::inv(wb));
        if (parent[ra] > parent[rb]) {
            swap(ra, rb);
            delta = G::inv(delta);
        }
        history.push_back({state, rb, parent[rb]});
        parent[ra] += parent[rb];
        parent[rb] = ra;
        weight[rb] = delta;
        bad[ra] += bad[rb];
        --components;
        return {true, true};
    }

    int get_state() const { return state; }

    void undo() {
        assert(state > 0);
        if (!history.empty() && history.back().state == state) restore();
        --state;
    }

    int snapshot() { return snap = state; }

    void rollback(int target = -1) {
        if (target == -1) target = min(snap, state);
        assert(0 <= target && target <= state);
        while (!history.empty() && history.back().state > target) restore();
        state = target;
    }
};

#endif

/**
 * @brief 重み付き rollback Union-Find
 */
