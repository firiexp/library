#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_PERSISTENT_UNIONFIND_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_PERSISTENT_UNIONFIND_CPP

#include "partially_persistent_unionfind.cpp"

class PersistentUnionFind {
    static constexpr int bits = 3, mask = (1 << bits) - 1;
    static constexpr int page = 10, span = 1 << page;
    using Node = array<int, 1 << bits>;

    struct Version {
        int id, count;
    };

    struct Single {
        int key, value;
    };

    struct State {
        int id, time;
    };

    int n, top = 0, threshold;
    vector<vector<Node>> pool;
    vector<Single> singles;
    vector<Version> roots;
    vector<State> branches;
    PartiallyPersistentUnionFind base{0};
    int current = 0;

    State state(Version v) const {
        if (v.id < 0) return branches[-v.id - 1];
        return {v.id, v.id ? 0 : n - v.count};
    }

    const Node &node(int id) const {
        return pool[id >> page][id & (span - 1)];
    }

    int read(int u, int a) const {
        for (int s = top; s; s -= bits) {
            u = node(u)[(a >> s) & mask];
            if (u <= 0) {
                if (!u) return 0;
                auto x = singles[-u - 1];
                return a == x.key ? x.value : 0;
            }
        }
        return node(u)[a & mask];
    }

    pair<int, int> find(State v, int a) const {
        if (v.time) a = base.root(v.time, a);
        if (!v.id) return {a, 0};
        while (true) {
            int x = read(v.id, a);
            if (x <= 0) return {a, x};
            a = x - 1;
        }
    }

    int cardinality(State v, pair<int, int> rep) const {
        return rep.second || !v.time ? 1 - rep.second : base.size(v.time, rep.first);
    }

    void initialize(int id) {
        base = PartiallyPersistentUnionFind(n);
        auto link = [&](int i, int p) {
            if (p > 0) current = base.unite(find({id, 0}, p - 1).first, i);
        };
        for (unsigned i = 0; i < unsigned(n);) {
            int u = id, s = top;
            while (s) {
                u = node(u)[(i >> s) & mask];
                if (u <= 0) break;
                s -= bits;
            }
            if (u > 0) {
                for (int j = 0; j <= mask; ++j) link(i + j, node(u)[j]);
                i += mask + 1;
            } else {
                if (u < 0) {
                    auto x = singles[-u - 1];
                    link(x.key, x.value);
                }
                i += 1u << s;
            }
        }
    }

    void write(int a, int val, int first) {
        auto &v = pool.back();
        Node *u = &v[first & (span - 1)];
        for (int s = top; s; s -= bits) {
            int &p = (*u)[(a >> s) & mask];
            if (p <= 0) {
                if (!p || singles[-p - 1].key == a) {
                    assert(singles.size() < numeric_limits<int>::max());
                    p = -1 - int(singles.size());
                    singles.push_back({a, val});
                    return;
                }
                auto x = singles[-p - 1];
                v.emplace_back();
                v.back()[(x.key >> (s - bits)) & mask] = s == bits ? x.value : p;
            } else if (p < first) {
                v.push_back(node(p));
            } else {
                u = &v[p & (span - 1)];
                continue;
            }
            p = (first & ~(span - 1)) + int(v.size() - 1);
            u = &v.back();
        }
        (*u)[a & mask] = val;
    }

    int update(int rt, int a, int b, int size) {
        if (pool.empty() || int(pool.back().size()) + 1 + 2 * (top / bits) > span) {
            pool.emplace_back();
        }
        assert(pool.size() <= size_t(numeric_limits<int>::max() / span) + 1);
        auto &v = pool.back();
        v.reserve(span);
        if (pool.size() == 1 && v.empty()) v.push_back({});
        int first = (int(pool.size() - 1) << page) + int(v.size());
        v.push_back(node(rt));
        write(a, 1 - size, first);
        write(b, a + 1, first);
        return first;
    }

    Version get(int t) const {
        assert(0 <= t && t < versions());
        return roots[t];
    }

    int append(Version v) {
        assert(versions() < numeric_limits<int>::max());
        roots.push_back(v);
        return latest_version();
    }

public:
    explicit PersistentUnionFind(int sz) : n(sz), roots{{0, n}} {
        assert(n >= 0);
        if (n > 1) top = (numeric_limits<unsigned>::digits - 1 - __builtin_clz(unsigned(n - 1))) / bits * bits;
        threshold = max(32, n / (16 * (top / bits + 1)));
    }

    int versions() const { return roots.size(); }
    int latest_version() const { return versions() - 1; }
    int count(int t) const { return get(t).count; }
    int count() const { return count(latest_version()); }

    int root(int t, int a) const {
        assert(0 <= a && a < n);
        return find(state(get(t)), a).first;
    }
    int root(int a) const { return root(latest_version(), a); }

    bool same(int t, int a, int b) const {
        assert(0 <= a && a < n && 0 <= b && b < n);
        State v = state(get(t));
        if (!v.id) return v.time ? base.same(v.time, a, b) : a == b;
        return a == b || find(v, a).first == find(v, b).first;
    }
    bool same(int a, int b) const { return same(latest_version(), a, b); }

    int size(int t, int a) const {
        assert(0 <= a && a < n);
        State v = state(get(t));
        if (!v.id) return v.time ? base.size(v.time, a) : 1;
        return cardinality(v, find(v, a));
    }
    int size(int a) const { return size(latest_version(), a); }

    int copy_version(int t) { return append(get(t)); }

    int unite(int t, int a, int b) {
        Version v = get(t);
        assert((0 <= a && a < n && 0 <= b && b < n) || (!n && !a && !b));
        if (a == b) return append(v);
        State s = state(v);
        auto x = find(s, a), y = find(s, b);
        if (x.first == y.first) return append(v);
        if (!s.id && s.time && s.time == current) {
            current = base.unite(x.first, y.first);
            return append({0, v.count - 1});
        }
        int left = cardinality(s, x), right = cardinality(s, y);
        if (left < right) swap(x, y);
        int id = update(s.id, x.first, y.first, left + right);
        if (s.time) {
            branches.push_back({id, s.time});
            id = -int(branches.size());
        } else if (!current && n >= 128 && n - v.count + 1 >= threshold) {
            initialize(id);
            assert(current == n - v.count + 1);
            id = 0;
        }
        return append({id, v.count - 1});
    }
    int unite(int a, int b) { return unite(latest_version(), a, b); }
};

#endif

/**
 * @brief 完全永続UnionFind(Fully Persistent Union Find)
 */
