#ifndef FIRIEXP_LIBRARY_GRAPH_INTERNAL_BIPARTITE_AUGMENT_CPP
#define FIRIEXP_LIBRARY_GRAPH_INTERNAL_BIPARTITE_AUGMENT_CPP

namespace graph_detail {
inline pair<int, bool> greedy_matching(const vector<int>& start, const vector<int>& elist,
                                       vector<int>& match_left, vector<int>& match_right, vector<int>& bfs_order) {
    int l = match_left.size(), r = match_right.size();
    int ret = 0, missing = 0;
    for (int u = 0; u < l; ++u) {
        if (start[u] == start[u + 1]) continue;
        for (int i = start[u]; i < start[u + 1]; ++i) {
            int v = elist[i];
            if (match_right[v] >= 0) continue;
            match_right[v] = u;
            match_left[u] = v;
            ++ret;
            break;
        }
        if (match_left[u] < 0) bfs_order[missing++] = u;
    }
    if (!missing || r == ret) return {ret, true};
    int credit = int(elist.size()) / 32, remaining = missing;
    for (int k = 0; k < missing && credit > 0; ++k) {
        int u = bfs_order[k];
        for (int i = start[u]; i < start[u + 1]; ++i) {
            int v = elist[i], s = match_right[v];
            credit -= start[s + 1] - start[s];
            int j = start[s];
            while (j < start[s + 1] && match_right[elist[j]] != -1) ++j;
            if (j < start[s + 1]) {
                match_right[elist[j]] = s;
                match_left[s] = elist[j];
                match_right[v] = u;
                match_left[u] = v;
                ++ret;
                --remaining;
                break;
            }
            if (credit <= 0) break;
        }
    }
    return {ret, remaining == 0 || ret == r};
}

inline int augment_forest(const vector<int>& start, const vector<int>& elist,
                         vector<int>& match_left, vector<int>& match_right, vector<int>& bfs_order,
                         vector<pair<int, int>>& forest) {
    int l = match_left.size();
    forest.assign(l, {-1, -1});
    int tail = 0;
    for (int i = 0; i < l; ++i) {
        if (match_left[i] >= 0 || start[i] == start[i + 1]) continue;
        forest[i].first = i;
        bfs_order[tail++] = i;
    }
    int count = 0;
    for (int k = 0; k < tail; ++k) {
        int x = bfs_order[k];
        int root = forest[x].first;
        if (match_left[root] >= 0) continue;
        for (int i = start[x]; i < start[x + 1]; ++i) {
            int y = elist[i], z = match_right[y];
            if (z < 0) {
                while (x >= 0) {
                    match_right[y] = x;
                    swap(match_left[x], y);
                    x = forest[x].second;
                }
                ++count;
                break;
            }
            if (forest[z].first >= 0) continue;
            forest[z] = {root, x};
            bfs_order[tail++] = z;
        }
    }
    return count;
}

struct BipartiteAugment {
    int l, r;
    const vector<int> &start, &elist;
    vector<int> &match_left, &match_right, &dist, &bfs_order;

    int build_layers(const vector<int>& pos, const vector<int>& adj) {
        int roots = 0, tail = 0;
        fill(dist.begin(), dist.end(), -1);
        auto visit = [&](int y, int d) {
            for (int i = pos[y]; i < pos[y + 1]; ++i) {
                int x = adj[i];
                if (dist[x] == -1) {
                    dist[x] = d;
                    bfs_order[tail++] = x;
                }
            }
        };
        for (int y = 0; y < r; ++y)
            if (match_right[y] == -1) visit(y, 1);

        for (int k = 0; k < tail; ++k) {
            int x = bfs_order[k];
            if (match_left[x] != -1) visit(match_left[x], dist[x] + 1);
            else bfs_order[roots++] = x;
        }
        return roots;
    }

    int blocking_paths(int roots) {
        int ret = 0;
        vector<pair<int, int>> path;
        for (int k = 0; k < roots; ++k) {
            int s = bfs_order[k], d = dist[s];
            path.clear();
            path.emplace_back(s, start[s]);
            dist[s] = -1;
            while (!path.empty()) {
                auto& [v, i] = path.back();
                if (i == start[v + 1]) {
                    path.pop_back();
                    continue;
                }
                int to = elist[i++];
                int u = match_right[to];
                if (u < 0) {
                    for (auto [a, j] : path) {
                        match_left[a] = elist[j - 1];
                        match_right[elist[j - 1]] = a;
                    }
                    ++ret;
                    break;
                }
                if (dist[u] != d - int(path.size())) continue;
                dist[u] = -1;
                path.emplace_back(u, start[u]);
            }
        }
        return ret;
    }

    int relabel(int roots, long long& budget) {
        int ret = 0;
        for (int k = 0; k < roots && budget > 0; ++k) {
            int u = bfs_order[k], threshold = dist[u];
            while (budget > 0) {
                budget -= start[u + 1] - start[u];
                int best = l, second = l, v = -1;
                for (int i = start[u]; i < start[u + 1]; ++i) {
                    int x = elist[i], a = match_right[x];
                    int w = a < 0 ? 0 : dist[a] < 0 ? l : dist[a];
                    if (w < best) {
                        second = best;
                        best = w;
                        v = x;
                    } else if (x != v && w < second) {
                        second = w;
                    }
                }
                if (best >= threshold) break;
                dist[u] = second < l ? second + 1 : l;
                match_left[u] = v;
                swap(u, match_right[v]);
                if (u < 0) {
                    ++ret;
                    break;
                }
                match_left[u] = -1;
            }
        }
        return ret;
    }

    int run(const vector<int>& pos, const vector<int>& adj, int ret, int bound) {
        int m = elist.size();
        long long budget = 32LL * m;
        while (ret < min(l, bound)) {
            int roots = build_layers(pos, adj);
            if (!roots) break;
            if (budget > m) {
                budget -= m;
                ret += relabel(roots, budget);
            } else {
                ret += blocking_paths(roots);
            }
        }
        return ret;
    }
};
}

#endif

/**
 * @brief 二部マッチングの増加路探索
 */
