#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../tree/structure/diameter_weighted.cpp"
#include "../tree/structure/diameter_from_edges.cpp"
#include "../tree/structure/diameter.cpp"

using Tree = vector<vector<pair<int, long long>>>;

void add_edge(Tree &g, int u, int v, long long w) {
    g[u].emplace_back(v, w);
    g[v].emplace_back(u, w);
}

void check_path(const Tree &g, long long length, const vector<int> &path) {
    int n = g.size();
    assert(!path.empty());
    vector<bool> seen(n);
    long long sum = 0;
    int prev = -1;
    for (int v : path) {
        assert(0 <= v && v < n && !seen[v]);
        seen[v] = true;
        if (prev != -1) {
            auto edge = find_if(g[v].begin(), g[v].end(), [&](auto e) { return e.first == prev; });
            assert(edge != g[v].end());
            sum += edge->second;
        }
        prev = v;
    }
    assert(sum == length);
}

void check(const Tree &g) {
    static mt19937 rng(812);
    int n = g.size();
    vector<tuple<int, int, long long>> edges;
    for (int v = 0; v < n; ++v) for (auto [u, w] : g[v]) {
        if (v < u) edges.emplace_back(v, u, w);
    }
    shuffle(edges.begin(), edges.end(), rng);
    for (auto &[a, b, w] : edges) if (rng() & 1) swap(a, b);
    auto [edge_length, edge_path] = tree_diameter_from_edges(n, edges);
    auto [length, path] = tree_diameter_path(g);
    auto [dist_length, ends] = tree_diameter(g);
    assert(diameter(g) == length && dist_length == length);
    assert(tree_diameter_weighted(g) == make_pair(length, ends));
    assert(tree_diameter_weighted_path(g) == make_pair(length, path));
    assert(edge_length == length);
    if (g.empty()) {
        assert(edge_path.empty());
        assert(length == 0 && path.empty());
        assert(ends == make_pair(-1, -1));
        return;
    }
    vector<vector<long long>> dist(n, vector<long long>(n));
    long long longest = 0;
    for (int s = 0; s < n; ++s) {
        auto dfs = [&](auto &&self, int v, int parent) -> void {
            for (auto [u, w] : g[v]) if (u != parent) {
                dist[s][u] = dist[s][v] + w;
                longest = max(longest, dist[s][u]);
                self(self, u, v);
            }
        };
        dfs(dfs, s, -1);
    }
    assert(length == longest);
    assert(0 <= ends.first && ends.first < n && 0 <= ends.second && ends.second < n);
    assert(dist[ends.first][ends.second] == longest);
    assert(!path.empty());
    assert(minmax(path.front(), path.back()) == minmax(ends.first, ends.second));
    check_path(g, length, path);
    check_path(g, edge_length, edge_path);
}

struct Weight {
    int x = 0;
    Weight() = default;
    explicit Weight(int x) : x(x) {}
    Weight(const Weight &) = default;
    Weight &operator=(const Weight &) = default;
    bool operator<(const Weight &w) const { return x < w.x; }
    Weight operator+(const Weight &w) const { return Weight(x + w.x); }
};

template<class T>
void check_limit(T maximum) {
    vector<vector<pair<int, T>>> g(5);
    auto add = [&](int u, int v, T w) {
        g[u].emplace_back(v, w);
        g[v].emplace_back(u, w);
    };
    add(0, 1, T(maximum - 1));
    add(1, 2, T(1));
    add(1, 3, T(0));
    add(3, 4, T(0));
    auto [len, path] = tree_diameter_weighted_path(g);
    assert(len == maximum && diameter(g) == maximum && path.size() == 3);
    if (path.front() == 2) reverse(path.begin(), path.end());
    assert((path == vector<int>{0, 1, 2}));
}

int main() {
    check({});
    check(Tree(1));
    check_limit(numeric_limits<signed char>::max());
    check_limit(numeric_limits<unsigned char>::max());
    check_limit(numeric_limits<short>::max());
    check_limit(numeric_limits<unsigned short>::max());
    check_limit(INT_MAX);
    check_limit(UINT_MAX);
    check_limit(LLONG_MAX);
    check_limit(ULLONG_MAX);
#if defined(__SIZEOF_INT128__)
    check_limit(__int128_t(~__uint128_t(0) >> 1));
    check_limit(~__uint128_t(0));
#endif
    vector<vector<pair<int, Weight>>> custom = {
        {{1, Weight(1)}, {2, Weight(2)}}, {{0, Weight(1)}},
        {{0, Weight(2)}, {3, Weight(3)}}, {{2, Weight(3)}}
    };
    auto [distance, vertices] = tree_diameter_path(custom);
    assert(distance.x == 6 && vertices.size() == 4);
    Tree star(4);
    for (int v = 1; v < 4; ++v) add_edge(star, 0, v, 0);
    check(star);
    star[0][1].second = star[2][0].second = 5000000000LL;
    check(star);

    Tree heavy(6);
    for (int v = 1; v < 6; ++v) add_edge(heavy, 0, v, LLONG_MAX / 2);
    check(heavy);

    mt19937 rng(441);
    for (int trial = 0; trial < 1000; ++trial) {
        int n = 1 + rng() % 16;
        Tree g(n);
        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        shuffle(order.begin(), order.end(), rng);
        for (int v = 1; v < n; ++v) add_edge(g, order[v], order[rng() % v], rng() % 5);
        check(g);
    }
    int n = 200000;
    Tree line(n);
    for (int v = 1; v < n; ++v) add_edge(line, v - 1, v, v % 2);
    auto [length, path] = tree_diameter_path(line);
    assert(length == n / 2 && int(path.size()) == n);
    if (path.front()) reverse(path.begin(), path.end());
    for (int i = 0; i < n; ++i) assert(path[i] == i);
}
