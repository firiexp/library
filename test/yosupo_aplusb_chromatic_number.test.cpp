#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../graph/subgraph/chromatic_number.cpp"

int brute_chromatic_number(int n, const vector<pair<int, int>> &edges) {
    vector<vector<int>> earlier(n);
    for (auto [u, v] : edges) earlier[max(u, v)].push_back(min(u, v));
    vector<int> color(n);
    int best = n;
    auto search = [&](auto &self, int v, int used) -> void {
        if (used >= best) return;
        if (v == n) {
            best = used;
            return;
        }
        for (int c = 0; c <= used; ++c) {
            if (any_of(earlier[v].begin(), earlier[v].end(), [&](int u) { return color[u] == c; })) continue;
            color[v] = c;
            self(self, v + 1, max(used, c + 1));
        }
    };
    search(search, 0, 0);
    return best;
}

vector<pair<int, int>> clique_edges(int n) {
    vector<pair<int, int>> pairs;
    for (int u = 0; u < n; ++u) {
        for (int v = 0; v < u; ++v) pairs.emplace_back(u, v);
    }
    return pairs;
}

ChromaticNumberBounds check_bounds(int n, const vector<pair<int, int>> &edges, int exact,
                                   int trials = 16, uint64_t seed = 0) {
    auto result = randomized_chromatic_bounds(n, edges, trials, seed);
    assert((int)result.clique.size() <= exact && exact <= result.color_count);
    assert((int)result.color.size() == n);
    set<int> colors(result.color.begin(), result.color.end());
    assert((int)colors.size() == result.color_count);
    for (int c : colors) assert(0 <= c && c < result.color_count);
    vector<vector<bool>> adjacent(n, vector<bool>(n));
    for (auto [u, v] : edges) {
        assert(result.color[u] != result.color[v]);
        adjacent[u][v] = adjacent[v][u] = true;
    }
    for (int v : result.clique) assert(0 <= v && v < n);
    for (size_t i = 0; i < result.clique.size(); ++i) {
        for (size_t j = 0; j < i; ++j) assert(adjacent[result.clique[i]][result.clique[j]]);
    }
    return result;
}

void check_exact(int n, const vector<pair<int, int>> &edges, int expected) {
    vector<uint32_t> neighbors(n);
    for (auto [u, v] : edges) {
        neighbors[u] |= 1u << v;
        neighbors[v] |= 1u << u;
    }
    assert(chromatic_number(n, edges) == expected);
    assert(chromatic_number_detail::solve(n, neighbors.data(), 0) == expected);
    assert(chromatic_number_detail::solve(n, neighbors.data(), n + 1) == expected);
}

void check_large_graphs() {
    check_exact(15, {{1, 0}, {0, 1}}, 2);
    check_exact(16, clique_edges(16), 16);
    vector<pair<int, int>> edges = clique_edges(30);
    assert(chromatic_number(30, edges) == 30);
    edges.pop_back();
    assert(chromatic_number(30, edges) == 29);
    edges.assign(10000, {0, 29});
    assert(chromatic_number(30, edges) == 2);
    edges.clear();
    for (int u = 0; u < 15; ++u)
        for (int v = 15; v < 30; ++v) edges.emplace_back(u, v);
    assert(chromatic_number(30, edges) == 2);
    edges.emplace_back(1, 4);
    assert(chromatic_number(30, edges) == 3);
    edges.clear();
    for (int u = 0; u < 30; ++u)
        for (int v = 0; v < u; ++v)
            if (u / 6 - v / 6 <= 1 || u / 6 - v / 6 == 4) edges.emplace_back(u, v);
    assert(chromatic_number(30, edges) == 15);
}

ChromaticNumberBounds scan_bounds(int n, const vector<pair<int, int>> &edges, int trials, uint64_t seed) {
    mt19937_64 rng(seed);
    vector<vector<int>> g(n);
    for (auto [u, v] : edges) {
        g[u].push_back(v);
        g[v].push_back(u);
    }
    ChromaticNumberBounds best{n, {}, {}};
    for (int t = 0; t < trials; ++t) {
        vector<int> color(n, -1), clique;
        vector<set<int>> used(n);
        vector<uint64_t> priority(n);
        for (auto &x : priority) x = rng();
        auto rank = [&](int v) {
            return make_tuple(used[v].size(), t % 2 ? 0 : g[v].size(), priority[v], v);
        };
        int count = 0;
        for (int i = 0; i < n; ++i) {
            int v = -1;
            for (int u = 0; u < n; ++u)
                if (color[u] < 0 && (v == -1 || rank(v) < rank(u))) v = u;
            int c = 0;
            while (used[v].count(c)) ++c;
            if (c == i) clique.push_back(v);
            color[v] = c;
            count = max(count, c + 1);
            for (int u : g[v]) used[u].insert(c);
        }
        if (!t || count < best.color_count) {
            best.color = color;
            best.color_count = count;
        }
        if (clique.size() > best.clique.size()) best.clique = clique;
        if ((int)best.clique.size() == best.color_count) break;
    }
    return best;
}

void compare_bounds(int n, const vector<pair<int, int>> &edges, int trials, uint64_t seed) {
    auto expected = scan_bounds(n, edges, trials, seed);
    auto actual = randomized_chromatic_bounds(n, edges, trials, seed);
    assert(actual.color_count == expected.color_count);
    assert(actual.color == expected.color);
    assert(actual.clique == expected.clique);
}

void check_color_sets() {
    for (int k : {1, 2, 63, 64, 65, 66, 127, 128, 129}) {
        auto edges = clique_edges(k);
        for (int v = 0; v < k; ++v) {
            edges.emplace_back(v, k + v);
            edges.emplace_back(k + v, 2 * k);
        }
        compare_bounds(2 * k + 3, edges, 3, UINT64_MAX);
        for (int v = 0; v < k; ++v) edges.emplace_back(k + v, v);
        compare_bounds(2 * k + 3, edges, 4, 17);
    }
    compare_bounds(0, {}, 2, 0);
    compare_bounds(19, {}, 2, 5);
    compare_bounds(10, vector<pair<int, int>>(5000, {2, 7}), 3, 16);
    mt19937_64 rng(1789);
    for (int trial = 0; trial < 120; ++trial) {
        int n = 2 + rng() % 35;
        vector<pair<int, int>> edges;
        int m = rng() % (n * n);
        for (int i = 0; i < m; ++i) {
            int a = rng() % n, b = rng() % (n - 1);
            edges.emplace_back(a, b + (b >= a));
        }
        compare_bounds(n, edges, 5, rng());
    }
}

int main() {
    check_color_sets();
    check_large_graphs();
    for (int n = 0; n <= 5; ++n) {
        auto pairs = clique_edges(n);
        for (int mask = 0; mask < (1 << pairs.size()); ++mask) {
            vector<pair<int, int>> edges;
            for (int e = 0; e < (int)pairs.size(); ++e) {
                if (mask >> e & 1) edges.push_back(pairs[e]);
            }
            int exact = brute_chromatic_number(n, edges);
            check_exact(n, edges, exact);
            auto bounds = check_bounds(n, edges, exact);
            assert(bounds.color_count == exact);
        }
    }
    mt19937 rng(554);
    for (int trial = 0; trial < 300; ++trial) {
        int n = 6 + rng() % 5, density = rng() % 101;
        vector<pair<int, int>> edges;
        for (int u = 0; u < n; ++u) {
            for (int v = 0; v < u; ++v) {
                if (int(rng() % 100) < density) edges.emplace_back(u, v);
            }
        }
        int exact = brute_chromatic_number(n, edges);
        check_exact(n, edges, exact);
        check_bounds(n, edges, exact, 4, trial);
    }
    vector<pair<int, int>> cycle;
    for (int u = 0; u < 19; ++u) cycle.emplace_back(u, (u + 1) % 19);
    assert(chromatic_number(20, {}) == 1);
    assert(chromatic_number(20, cycle) == 3);
    assert(chromatic_number(20, clique_edges(5)) == 5);
    assert(chromatic_number(20, clique_edges(20)) == 20);
    vector<pair<int, int>> cycle21;
    for (int u = 0; u < 21; ++u) cycle21.emplace_back(u, (u + 1) % 21);
    assert(chromatic_number(21, {}) == 1);
    assert(chromatic_number(21, cycle21) == 3);
    assert(chromatic_number(21, clique_edges(5)) == 5);
    assert(chromatic_number(21, clique_edges(21)) == 21);
    assert(chromatic_number(30, {}) == 1);

    vector<pair<int, int>> hard = {
        {2, 0}, {2, 1}, {3, 0}, {4, 1}, {5, 0}, {5, 1},
        {5, 3}, {5, 4}, {6, 2}, {6, 3}, {6, 4}
    };
    int exact = chromatic_number(7, hard);
    auto first = check_bounds(7, hard, exact, 1, 42);
    auto more = check_bounds(7, hard, exact, 16, 42);
    auto repeat = check_bounds(7, hard, exact, 16, 42);
    assert(exact == 3 && first.color_count == 4);
    assert(more.color_count == 3 && more.clique.size() == 3);
    assert(more.color == repeat.color && more.clique == repeat.clique);

    vector<pair<int, int>> cycle65;
    for (int v = 0; v < 65; ++v) cycle65.emplace_back(v, (v + 1) % 65);
    auto odd_cycle = check_bounds(65, cycle65, 3);
    assert(odd_cycle.clique.size() == 2 && odd_cycle.color_count == 3);
    auto complete = check_bounds(73, clique_edges(73), 73);
    assert(complete.clique.size() == 73 && complete.color_count == 73);
    vector<pair<int, int>> multipartite;
    for (int v = 0; v < 85; ++v) {
        for (int u = 0; u < v; ++u) {
            if (u % 5 != v % 5) multipartite.emplace_back(v, u);
        }
    }
    auto five_part = check_bounds(85, multipartite, 5);
    assert(five_part.clique.size() == 5 && five_part.color_count == 5);
}
