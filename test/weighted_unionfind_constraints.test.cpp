#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/unionfind/weightedunionfind.cpp"

struct AddGroup {
    using T = long long;
    static T e() { return 0; }
    static T op(T a, T b) { return a + b; }
    static T inv(T a) { return -a; }
    static T random(mt19937 &rng) { return int(rng() % 21) - 10; }
};

struct PermutationGroup {
    using T = array<int, 4>;
    static T e() { return {0, 1, 2, 3}; }
    static T op(T a, T b) {
        T c;
        for (int i = 0; i < 4; ++i) c[i] = a[b[i]];
        return c;
    }
    static T inv(T a) {
        T b;
        for (int i = 0; i < 4; ++i) b[a[i]] = i;
        return b;
    }
    static T random(mt19937 &rng) {
        T a = e();
        shuffle(a.begin(), a.end(), rng);
        return a;
    }
};

template<class G>
inline void check() {
    using T = typename G::T;
    mt19937 rng(320);
    WeightedUnionFind<G> empty(0);
    assert(as_const(empty).count() == 0);
    for (int n = 1; n <= 10; ++n) {
        for (int tc = 0; tc < 100; ++tc) {
            WeightedUnionFind<G> uf(n);
            vector<vector<pair<int, T>>> graph(n);
            int components = n;
            auto differences = [&](int source) {
                vector<optional<T>> distance(n);
                vector<int> queue{source};
                distance[source] = G::e();
                for (int i = 0; i < (int)queue.size(); ++i) {
                    int v = queue[i];
                    for (auto [to, w] : graph[v]) {
                        if (distance[to]) continue;
                        distance[to] = G::op(*distance[v], w);
                        queue.push_back(to);
                    }
                }
                return distance;
            };
            for (int step = 0; step < 80; ++step) {
                int u = rng() % n, v = step % 11 == 0 ? u : rng() % n;
                if (n >= 3 && step == 0) u = 1, v = 2;
                if (n >= 3 && step == 1) u = 0, v = 1;
                auto distance = differences(u);
                T w = distance[v] && step % 2 ? *distance[v] : G::random(rng);
                bool expected_merged = !distance[v];
                bool expected_ok = expected_merged || *distance[v] == w;
                if (expected_merged) --components;
                typename WeightedUnionFind<G>::ConstraintResult result = uf.unite(u, v, w);
                assert(result.ok == expected_ok);
                assert(result.merged == expected_merged);
                assert(!result == !expected_ok);
                if (result && result.merged) {
                    graph[u].emplace_back(v, w);
                    graph[v].emplace_back(u, G::inv(w));
                }
                auto repeated = uf.unite(u, v, w);
                assert(bool(repeated) == expected_ok && !repeated.merged);
                auto reversed = uf.unite(v, u, G::inv(w));
                assert(bool(reversed) == expected_ok && !reversed.merged);
                assert(as_const(uf).count() == components);
                for (int a = 0; a < n; ++a) {
                    auto oracle = differences(a);
                    int count = 0;
                    for (int b = 0; b < n; ++b) {
                        assert(uf.same(a, b) == oracle[b].has_value());
                        assert(uf.try_diff(a, b) == oracle[b]);
                        if (oracle[b]) {
                            ++count;
                            assert(uf.diff(a, b) == *oracle[b]);
                        }
                    }
                    assert(uf.size(a) == count);
                }
            }
        }
    }
}

struct CountedGroup : PermutationGroup {
    static inline int products = 0, inverses = 0;
    static T op(T a, T b) {
        ++products;
        return PermutationGroup::op(a, b);
    }
    static T inv(T a) {
        ++inverses;
        return PermutationGroup::inv(a);
    }
};

inline void check_operations() {
    using G = PermutationGroup;
    using C = CountedGroup;
    G::T p{1, 0, 2, 3}, q{0, 2, 1, 3}, r{0, 1, 3, 2};
    WeightedUnionFind<C> uf(8);
    uf.unite(0, 1, p);
    uf.unite(0, 6, q);
    uf.unite(2, 3, q);
    uf.unite(2, 5, p);
    uf.unite(0, 2, r);
    auto link = G::op(G::inv(q), p);
    C::products = C::inverses = 0;
    auto same = uf.unite(3, 5, link);
    auto conflict = uf.unite(3, 5, G::e());
    assert(same && !same.merged && !conflict && !conflict.merged);
    assert(C::inverses == 0);
    assert(uf.try_diff(3, 5) == link);
    assert(uf.weight(3) == G::op(r, q));
    assert(uf.weight(5) == G::op(r, p));
    C::products = C::inverses = 0;
    int root = uf.root(3);
    assert(root == uf.root(5) && !C::products && !C::inverses);
    auto merged = uf.unite(4, 5, r);
    assert(merged && merged.merged && C::inverses <= 1);
    assert(uf.diff(4, 5) == r && uf.diff(5, 4) == G::inv(r));
    assert(!uf.try_diff(7, 4));

    WeightedUnionFind<C> chain(8);
    for (int i = 0; i < 8; i += 2) chain.unite(i, i + 1, p);
    chain.unite(0, 2, q);
    chain.unite(4, 6, q);
    chain.unite(0, 4, r);
    auto nested = chain.unite(7, 6, G::inv(p));
    assert(nested && !nested.merged);
    assert(chain.weight(6) == G::op(r, q));
    assert(chain.weight(7) == G::op(G::op(r, q), p));
    assert(chain.diff(0, 0) == G::e());
    assert(chain.size(6) == 8 && chain.count() == 1);
}

int main() {
    check_operations();
    check<AddGroup>();
    check<PermutationGroup>();
}
