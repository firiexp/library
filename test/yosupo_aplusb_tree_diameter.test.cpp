#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../tree/structure/diameter.cpp"

using Tree = vector<vector<int>>;

inline void add_edge(Tree &g, int u, int v) {
    g[u].push_back(v);
    g[v].push_back(u);
}

inline void check(const Tree &g) {
    auto [length, ends] = tree_diameter(g);
    auto [path_length, path] = tree_diameter_path(g);
    assert(diameter(g) == length && path_length == length);
    if (g.empty()) {
        assert(length == 0 && ends == make_pair(-1, -1) && path.empty());
        return;
    }
    int n = g.size(), longest = 0;
    assert(0 <= ends.first && ends.first < n && 0 <= ends.second && ends.second < n);
    for (int start = 0; start < n; ++start) {
        vector<int> dist(n, -1);
        queue<int> q;
        q.push(start);
        dist[start] = 0;
        while (!q.empty()) {
            int v = q.front();
            q.pop();
            for (int to : g[v]) if (dist[to] == -1) {
                dist[to] = dist[v] + 1;
                q.push(to);
            }
        }
        longest = max(longest, *max_element(dist.begin(), dist.end()));
        if (start == ends.first) assert(dist[ends.second] == length);
    }
    assert(length == longest && int(path.size()) == length + 1);
    assert(minmax(path.front(), path.back()) == minmax(ends.first, ends.second));
    vector<bool> seen(n);
    for (int i = 0; i < int(path.size()); ++i) {
        int v = path[i];
        assert(0 <= v && v < n && !seen[v]);
        seen[v] = true;
        if (i) assert(find(g[v].begin(), g[v].end(), path[i - 1]) != g[v].end());
    }
}

int main() {
    check({});
    check(Tree(1));
    Tree star(7), chain(7);
    for (int v = 1; v < 7; ++v) {
        add_edge(star, 0, v);
        add_edge(chain, v - 1, v);
    }
    check(star);
    check(chain);
    Tree arms(20001);
    for (int i = 1; i <= 10000; ++i) {
        add_edge(arms, i, 0);
        add_edge(arms, i, i + 10000);
    }
    auto [arm_length, arm_path] = tree_diameter_path(arms);
    assert(arm_length == 4 && arm_path.size() == 5 && arm_path[2] == 0);
    assert(arm_path[0] == arm_path[1] + 10000 && arm_path[4] == arm_path[3] + 10000);
    assert(arm_path[1] != arm_path[3]);
    Tree branched(19);
    for (int v = 0; v < 9; ++v) {
        add_edge(branched, v, v + 1);
        add_edge(branched, v, v + 10);
    }
    check(branched);
    for (auto &row : branched) reverse(row.begin(), row.end());
    check(branched);
    mt19937 rng(689);
    for (int trial = 0; trial < 500; ++trial) {
        int n = 1 + rng() % 20;
        Tree g(n);
        for (int v = 1; v < n; ++v) add_edge(g, v, rng() % v);
        for (auto &edges : g) shuffle(edges.begin(), edges.end(), rng);
        check(g);
    }
    int n = 200000;
    Tree line(n);
    for (int v = 1; v < n; ++v) add_edge(line, v - 1, v);
    auto [length, path] = tree_diameter_path(line);
    assert(diameter(line) == n - 1 && length == n - 1 && int(path.size()) == n);
    assert(abs(path.front() - path.back()) == n - 1);
    for (int i = 1; i < n; ++i) assert(abs(path[i - 1] - path[i]) == 1);
}
