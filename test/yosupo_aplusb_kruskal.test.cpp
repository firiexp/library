#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../graph/spanning_tree/kruskal.cpp"

template<class T>
inline void check(int n, vector<KruskalEdge<T>> edges) {
    auto got = kruskal(n, edges);
    for (int i = 0; i < (int)edges.size(); ++i) {
        if (edges[i].idx == -1) edges[i].idx = i;
    }
    sort(edges.begin(), edges.end(), [](const auto &a, const auto &b) {
        return tie(a.cost, a.idx) < tie(b.cost, b.idx);
    });
    UnionFind uf(n);
    vector<int> ids;
    T cost = 0;
    for (const auto &e : edges) {
        if (!uf.unite(e.from, e.to)) continue;
        cost += e.cost;
        ids.push_back(e.idx);
    }
    if (uf.count() > 1) {
        assert(!got.exists && got.cost == 0 && got.edge_id.empty());
    } else {
        assert(got.exists && got.cost == cost && got.edge_id == ids);
    }
}

template<class T>
inline void extreme() {
    T low = numeric_limits<T>::lowest();
    T high = numeric_limits<T>::max();
    auto good = kruskal<T>(4, {{0, 1, low}, {1, 2, -1}, {2, 3, 1}});
    assert(good.exists && good.cost == low && good.edge_id == vector<int>({0, 1, 2}));
    auto none = kruskal<T>(4, {{0, 1, high}, {1, 2, 1}, {0, 2, high}});
    assert(!none.exists && none.cost == 0 && none.edge_id.empty());
}

inline void check_prim(int n, const vector<KruskalEdge<long long>> &edges) {
    using Step = tuple<long long, int, int>;
    vector<vector<Step>> g(n);
    for (int i = 0; i < int(edges.size()); ++i) {
        auto e = edges[i];
        if (e.idx == -1) e.idx = i;
        g[e.from].emplace_back(e.cost, e.idx, e.to);
        g[e.to].emplace_back(e.cost, e.idx, e.from);
    }
    vector<bool> seen(n);
    priority_queue<Step, vector<Step>, greater<Step>> q;
    vector<pair<long long, int>> used;
    seen[0] = true;
    for (const auto &e : g[0]) q.push(e);
    while (!q.empty() && int(used.size()) < n - 1) {
        auto [w, id, v] = q.top();
        q.pop();
        if (seen[v]) continue;
        seen[v] = true;
        used.emplace_back(w, id);
        for (const auto &e : g[v]) if (!seen[get<2>(e)]) q.push(e);
    }
    auto got = kruskal(n, edges);
    assert(got.exists == (int(used.size()) == n - 1));
    if (!got.exists) {
        assert(got.cost == 0 && got.edge_id.empty());
        return;
    }
    sort(used.begin(), used.end());
    long long cost = 0;
    vector<int> ids;
    for (auto [w, id] : used) {
        cost += w;
        ids.push_back(id);
    }
    assert(got.cost == cost && got.edge_id == ids);
}

struct Weight {
    int value;
    explicit Weight(int value) : value(value) {}
    bool operator<(const Weight &b) const { return value < b.value; }
    Weight &operator+=(const Weight &b) {
        value += b.value;
        return *this;
    }
};

int main() {
    check<int>(0, {});
    check<int>(1, {});
    auto ordered = kruskal<Weight>(3, {{1, 2, Weight(1), 6}, {1, 0, Weight(1), 3}, {0, 2, Weight(-1), 9}});
    assert(ordered.exists && ordered.cost.value == 0 && ordered.edge_id == vector<int>({9, 3}));
    extreme<int>();
    extreme<long long>();
#if defined(__SIZEOF_INT128__)
    extreme<__int128_t>();
#endif
    mt19937 rng(17);
    for (int m : {1023, 1024, 2047, 2048, 4095, 4096, 16384}) {
        for (int mode = 0; mode < 12; ++mode) {
            int n = mode < 3 ? 59 : m / 4;
            int k = n - (mode < 2);
            vector<KruskalEdge<long long>> edges;
            for (int i = 0; i < m; ++i) {
                int u = i < k - 1 ? i + 1 : rng() % k;
                int v = i < k - 1 ? rng() % (i + 1) : rng() % k;
                int id = -1;
                long long w = int(rng());
                if (mode == 1 && i == m - 1) u = n - 1, w = 1LL << 50;
                if (mode == 2 || mode == 4) w = i % 5 == 0 ? w : 0, id = int(rng() % 127) - 8;
                if (mode == 5) w *= 1LL << 15;
                if (mode == 6 || mode == 7) w = (rng() % (16384 + mode - 6)) * (1LL << 23);
                if (mode == 8) w = 2 * (i % (m / 2 + 1)) + (i > m / 2);
                if (mode == 9) w = (i % 7) - 3, id = m - i;
                if (mode == 10) w = (i % 7) - 3, id = int(rng());
                if (mode == 11) w = int(rng() % 3) * (1LL << 44), id = int(rng());
                edges.emplace_back(u, v, w, id);
            }
            check_prim(n, edges);
        }
    }
    for (int ratio : {6, 32}) {
        for (int d : {-1, 0, 1}) {
            int n = 700, m = ratio * n + d;
            vector<KruskalEdge<long long>> edges;
            for (int i = 0; i < m - 1; ++i) {
                int u = i % (n - 1), v = (u + 1) % (n - 1);
                long long w = i % 7 == 0 ? -1000000000LL : (int)(rng() % 100007);
                edges.emplace_back(u, v, w, d ? -1 : m - i);
            }
            check_prim(n, edges);
            edges.emplace_back(10, n - 1, 3000000000LL);
            check_prim(n, edges);
        }
    }
    for (int m : {13, 1023, 1024, 1025, 4096, 40000}) {
        for (int mode = 0; mode < 14; ++mode) {
            int n = 301;
            vector<KruskalEdge<long long>> edges;
            for (int i = 0; i < m; ++i) {
                int k = n - (mode == 12);
                int u = rng() % k, v = rng() % k;
                int id = mode < 6 ? -1 : (int)(rng() % 9999) - 500;
                long long w = (int)rng();
                if (mode == 0) w = i;
                if (mode == 1) w = -i;
                if (mode == 2) {
                    w = i == 0 ? LLONG_MAX : i;
                    if (!i) v = u;
                }
                if (mode == 3 || mode == 6) w = 7;
                if (mode == 4 || mode == 7) w %= 7;
                if (mode == 5 || mode == 8) w *= 1LL << 19;
                if (mode == 9) id = m - i;
                if (mode == 10) id = i / 2;
                if (mode == 11) id = i == 0 ? INT_MAX : INT_MIN + i;
                if (mode == 13) {
                    w = i % 2 ? -1 : 1;
                    id = i % 5;
                }
                edges.emplace_back(u, v, w, id);
            }
            if (mode >= 4) {
                edges.emplace_back(0, 0, LLONG_MIN, INT_MIN);
                edges.emplace_back(0, 0, LLONG_MAX, INT_MAX);
            }
            check(n, edges);
        }
    }
    vector<KruskalEdge<unsigned long long>> wide;
    vector<KruskalEdge<int>> small;
    vector<KruskalEdge<double>> real;
    for (int i = 0; i < 5000; ++i) {
        int u = rng() % 100, v = rng() % 100;
        int x = int(rng() % 2049) - 1024;
        wide.emplace_back(u, v, (1ULL << 56) + x);
        small.emplace_back(u, v, x);
        real.emplace_back(u, v, x * 0.5);
    }
    wide.emplace_back(0, 0, ULLONG_MAX);
    small.emplace_back(0, 0, INT_MIN);
    small.emplace_back(0, 0, INT_MAX);
    check(100, wide);
    check(100, small);
    check(100, real);
}
