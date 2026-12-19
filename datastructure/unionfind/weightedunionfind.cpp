#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_WEIGHTEDUNIONFIND_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_WEIGHTEDUNIONFIND_CPP

template <class G>
class WeightedUnionFind {
    using T = typename G::T;
    vector<int> uni;
    vector<T> weights;
    int components;

public:
    struct ConstraintResult {
        bool ok, merged;

        explicit operator bool() const { return ok; }
    };

    explicit WeightedUnionFind(int n) : uni(n, -1), weights(n, G::e()), components(n) {}

    int root(int a) {
        if (uni[a] < 0) return a;
        int p = uni[a];
        int r = root(p);
        weights[a] = G::op(weights[p], weights[a]);
        return uni[a] = r;
    }

    T weight(int a) {
        root(a);
        return weights[a];
    }

    bool same(int a, int b) {
        return root(a) == root(b);
    }

    ConstraintResult unite(int a, int b, T w) {
        int ra = root(a), rb = root(b);
        if (ra == rb) {
            return {G::op(G::inv(weights[a]), weights[b]) == w, false};
        }
        w = G::op(weights[a], G::op(w, G::inv(weights[b])));
        a = ra;
        b = rb;
        if (uni[a] > uni[b]) {
            swap(a, b);
            w = G::inv(w);
        }
        uni[a] += uni[b];
        uni[b] = a;
        weights[b] = w;
        --components;
        return {true, true};
    }

    int count() const { return components; }

    int size(int a) {
        return -uni[root(a)];
    }

    optional<T> try_diff(int x, int y) {
        if (!same(x, y)) return nullopt;
        return G::op(G::inv(weights[x]), weights[y]);
    }

    T diff(int x, int y) {
        return G::op(G::inv(weight(x)), weight(y));
    }
};

/*
struct Group {
    using T = long long;
    static T op(T a, T b) { return a + b; }
    static T inv(T a) { return -a; }
    static T e() { return 0; }
};
*/

#endif

/**
 * @brief 重み付きUnionFind(Weighted Union Find)
 */
