#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../graph/internal/bipartite_augment.cpp"

inline int optimum(int l, int r, const vector<pair<int, int>>& edges) {
    vector<int> cost(1 << r, -1);
    cost[0] = 0;
    for (int x = 0; x < l; ++x) {
        for (int mask = (1 << r) - 1; mask >= 0; --mask) {
            if (cost[mask] < 0) continue;
            for (auto [u, v] : edges) {
                if (u == x && !(mask >> v & 1))
                    cost[mask | (1 << v)] = cost[mask] + 1;
            }
        }
    }
    return *max_element(cost.begin(), cost.end());
}

inline void check(int l, int r, const vector<pair<int, int>>& edges, mt19937& rng) {
    int best = optimum(l, r, edges);
    vector<int> start(l + 1), pos(r + 1), adj(edges.size()), to(edges.size());
    for (auto [u, v] : edges) {
        ++start[u];
        ++pos[v];
    }
    for (int i = 0; i < l; ++i) start[i + 1] += start[i];
    for (int j = 0; j < r; ++j) pos[j + 1] += pos[j];
    for (auto [u, v] : edges) {
        to[--start[u]] = v;
        adj[--pos[v]] = u;
    }
    for (int mode = 0; mode < 4; ++mode) {
        vector<int> left(l, -1), right(r, -1), dist(l), order(l);
        graph_detail::BipartiteAugment search{l, r, start, to, left, right, dist, order};
        int count = 0;
        if (!mode) {
            auto [size, done] = graph_detail::greedy_matching(start, to, left, right, order);
            count = size;
            if (done) assert(count == best);
        } else {
            for (auto [u, v] : edges) {
                if (left[u] != -1 || right[v] != -1 || rng() % 3 != 0) continue;
                left[u] = v;
                right[v] = u;
                ++count;
            }
        }
        if (mode == 3) {
            vector<pair<int, int>> forest;
            for (;;) {
                int gain = graph_detail::augment_forest(start, to, left, right, order, forest);
                if (!gain) break;
                count += gain;
                assert(count <= best);
            }
        } else if (mode == 2) {
            for (;;) {
                int roots = search.build_layers(pos, adj);
                if (!roots) break;
                int gain = search.blocking_paths(roots);
                assert(gain > 0);
                count += gain;
            }
        } else {
            count = search.run(pos, adj, count, r);
        }
        assert(count == best);
        assert(l - std::count(left.begin(), left.end(), -1) == best);
        assert(r - std::count(right.begin(), right.end(), -1) == best);
        for (int i = 0; i < l; ++i) {
            if (left[i] < 0) continue;
            assert(right[left[i]] == i);
            assert(find(edges.begin(), edges.end(), make_pair(i, left[i])) != edges.end());
        }
    }
}

int main() {
    mt19937 rng(37451);
    for (int t = 0; t < 4000; ++t) {
        int l = rng() % 9, r = rng() % 9;
        vector<pair<int, int>> edges;
        int m = l && r ? rng() % (2 * l * r + 1) : 0;
        for (int j = 0; j < m; ++j) edges.emplace_back(rng() % l, rng() % r);
        check(l, r, edges, rng);
    }
}
