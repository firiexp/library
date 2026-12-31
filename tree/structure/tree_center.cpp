#ifndef FIRIEXP_LIBRARY_TREE_STRUCTURE_TREE_CENTER_CPP
#define FIRIEXP_LIBRARY_TREE_STRUCTURE_TREE_CENTER_CPP

inline pair<int, vector<int>> tree_center(const vector<vector<int>> &g) {
    assert(g.size() <= size_t(numeric_limits<int>::max()));
    int n = int(g.size());
    if (n == 0) return {0, {}};
    if (n == 1) return {0, {0}};
    constexpr int removed = -2;
    unique_ptr<int[]> degree_or_next(new int[n]);
    int head = -1;
    for (int v = 0; v < n; ++v) {
        int d = int(g[v].size());
        assert(0 < d && d < n);
        degree_or_next[v] = d == 1 ? exchange(head, v) : d;
    }
    int radius = 0, from_zero = 0, remaining = n;
    while (remaining > 2) {
        assert(head >= 0);
        ++radius;
        int curr = exchange(head, -1);
        while (curr >= 0) {
            int v = curr;
            curr = exchange(degree_or_next[v], removed);
            for (int u : g[v]) {
                assert(0 <= u && u < n);
                if (degree_or_next[u] == removed) continue;
                if (--remaining == 1) return {radius, {u}};
                if (v == from_zero) from_zero = u;
                if (--degree_or_next[u] == 1) degree_or_next[u] = exchange(head, u);
                break;
            }
        }
    }
    assert(head >= 0 && degree_or_next[head] >= 0);
    int other = head == from_zero ? degree_or_next[head] : head;
    return {radius + 1, {other, from_zero}};
}

/**
 * @brief 木の中心(Tree Center)
 */

#endif
