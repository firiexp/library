#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_WEIGHTEDUNIONFIND_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_WEIGHTEDUNIONFIND_CPP

template <class G>
class WeightedUnionFind {
    using T = typename G::T;
    vector<int> uni;
    vector<T> weights;
    int components;

#if defined(__GNUC__) || defined(__clang__)
    __attribute__((noinline))
#endif
    int compress(int a, int p) {
        int r = uni[p];
        if (uni[r] >= 0) r = compress(p, r);
        weights[a] = G::op(weights[p], weights[a]);
        return uni[a] = r;
    }

public:
    struct ConstraintResult {
        bool ok, merged;

        explicit operator bool() const { return ok; }
    };

    explicit WeightedUnionFind(int n) : components(n) {
        assert(n >= 0);
        uni.assign(n, -1);
        weights.assign(n, G::e());
    }

    int root(int a) {
        assert(0 <= a && a < int(uni.size()));
        int p = uni[a];
        if (p < 0) return a;
        return uni[p] < 0 ? p : compress(a, p);
    }

    T weight(int a) {
        root(a);
        return weights[a];
    }

    bool same(int a, int b) {
        assert(0 <= a && a < int(uni.size()) && 0 <= b && b < int(uni.size()));
        if (uni[a] == uni[b]) return uni[a] >= 0 || a == b;
        return root(a) == root(b);
    }

    ConstraintResult unite(int a, int b, T w) {
        assert(0 <= a && a < int(uni.size()) && 0 <= b && b < int(uni.size()));
        if (uni[a] >= 0 && uni[a] == uni[b]) return {G::op(weights[a], w) == weights[b], false};
        int ra = root(a), rb = root(b);
        if (ra != a) w = G::op(weights[a], w);
        if (ra == rb) return {w == weights[b], false};
        if (uni[ra] > uni[rb]) {
            w = G::inv(w);
            if (rb != b) w = G::op(weights[b], w);
            swap(ra, rb);
        } else if (rb != b) {
            w = G::op(w, G::inv(weights[b]));
        }
        uni[ra] += uni[rb];
        uni[rb] = ra;
        weights[rb] = w;
        --components;
        return {true, true};
    }

    int count() const { return components; }

    int size(int a) {
        return -uni[root(a)];
    }

    optional<T> try_diff(int x, int y) {
        if (!same(x, y)) return nullopt;
        if (x == y) return G::e();
        if (uni[x] < 0) return weights[y];
        if (uni[y] < 0) return G::inv(weights[x]);
        return G::op(G::inv(weights[x]), weights[y]);
    }

    T diff(int x, int y) {
        assert(0 <= x && x < int(uni.size()) && 0 <= y && y < int(uni.size()));
        if (x == y) return G::e();
        if (uni[x] != uni[y] || uni[x] < 0) {
            [[maybe_unused]] bool ok = root(x) == root(y);
            assert(ok);
        }
        if (uni[x] < 0) return weights[y];
        if (uni[y] < 0) return G::inv(weights[x]);
        return G::op(G::inv(weights[x]), weights[y]);
    }
};

#endif

/**
 * @brief 重み付きUnionFind(Weighted Union Find)
 */
