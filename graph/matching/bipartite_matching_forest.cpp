#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_BIPARTITE_MATCHING_FOREST_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_BIPARTITE_MATCHING_FOREST_CPP

#include "hopcroft_karp.cpp"

inline vector<int> bipartite_matching_forest(int l, int r, const vector<pair<int, int>>& edges) {
    vector<int> left(l, -1), right(r, -1);
    if (edges.empty()) return left;
    vector<int> start(l + 1);
    for (auto [a, b] : edges) ++start[a + 1];
    bool paths = *max_element(start.begin(), start.end()) <= 2;
    bool transposed = !paths && l >= r / 2 && find(start.begin(), start.end(), 1) != start.end();
    vector<int> to(edges.size()), order, degree, other;
    auto build = [&] {
        for (int i = 0; i < l; ++i) start[i + 1] += start[i];
        order = start;
    };
    if (transposed) {
        swap(left, right);
        swap(l, r);
        degree = move(start);
        degree.erase(degree.begin());
        other.resize(r);
        start.assign(l + 1, 0);
        for (auto [a, b] : edges) ++start[b + 1];
        build();
        for (auto [a, b] : edges) {
            to[order[b]++] = a;
            other[a] ^= b;
        }
    } else {
        build();
        for (auto [a, b] : edges) to[order[a]++] = b;
    }
    int count = 0;
    if (!transposed) {
        int active = 0;
        for (int a = 0; a < l; ++a) {
            if (start[a] == start[a + 1]) continue;
            ++active;
            for (int i = start[a]; i < start[a + 1]; ++i) {
                int b = to[i];
                if (right[b] != -1) continue;
                left[a] = b;
                right[b] = a;
                ++count;
                break;
            }
        }
        if (count == active || count == r) return left;
    }
    if (transposed || paths) {
        if (paths) {
            fill(left.begin(), left.end(), -1);
            fill(right.begin(), right.end(), -1);
            count = 0;
            degree.resize(r);
            other.resize(r);
            for (auto [a, b] : edges) {
                ++degree[b];
                other[b] ^= a;
            }
        }
        vector<int> leaves;
        leaves.reserve(r);
        for (int b = 0; b < r; ++b) if (degree[b] == 1) leaves.push_back(b);
        int next = l;
        while (true) {
            int x, y;
            if (!leaves.empty()) {
                y = leaves.back();
                leaves.pop_back();
                if (degree[y] != 1) continue;
                x = other[y];
            } else {
                while (next && left[next - 1] != -1) --next;
                if (!next) break;
                x = --next;
                y = -1;
                for (int i = start[x]; i < start[x + 1]; ++i) {
                    int v = to[i];
                    if (right[v] == -1 && (y == -1 || degree[v] < degree[y])) y = v;
                }
                if (y == -1) continue;
            }
            left[x] = y;
            right[y] = x;
            ++count;
            for (int i = start[x]; i < start[x + 1]; ++i) {
                int v = to[i];
                other[v] ^= x;
                if (--degree[v] == 1 && right[v] == -1) leaves.push_back(v);
            }
        }
    }
    if (count == l || count == r) return transposed ? move(right) : move(left);
    int roots = 0;
    for (int i = 0; i < l; ++i) {
        if (left[i] == -1 && start[i] < start[i + 1]) order[roots++] = i;
    }
    if (!roots) return transposed ? move(right) : move(left);
    vector<int> root = move(degree), prev = move(other), cursor(l);
    root.resize(l);
    prev.resize(l);
    for (long long round = 1; roots && count < r; ++round) {
        if (round * round > max(l, r)) {
            HopcroftKarp hk(l, r);
            for (auto [a, b] : edges) {
                if (transposed) swap(a, b);
                hk.add_edge(a, b);
            }
            hk.match_left = move(left);
            hk.match_right = move(right);
            hk.max_matching();
            return transposed ? move(hk.match_right) : move(hk.match_left);
        }
        fill(root.begin(), root.end(), -1);
        order.resize(roots);
        for (int i = 0; i < roots; ++i) {
            int x = order[i];
            root[x] = x;
            prev[x] = -1;
            cursor[x] = start[x];
        }
        int before = count;
        for (size_t head = 0; head < order.size(); ++head) {
            int x = order[head];
            if (left[root[x]] != -1) continue;
            for (int i = cursor[x]; i < start[x + 1]; ++i) {
                int y = to[i], z = right[y];
                if (z == -1) {
                    while (x != -1) {
                        right[y] = x;
                        swap(left[x], y);
                        x = prev[x];
                    }
                    ++count;
                    break;
                }
                if (root[z] != -1) continue;
                root[z] = root[x];
                prev[z] = x;
                cursor[z] = start[z];
                order.push_back(z);
                if (start[x + 1] - start[x] >= 8 && i + 1 < start[x + 1]) {
                    cursor[x] = i + 1;
                    order.push_back(x);
                    break;
                }
            }
        }
        if (before == count) break;
        int remaining = 0;
        for (int i = 0; i < roots; ++i) {
            if (left[order[i]] == -1) order[remaining++] = order[i];
        }
        roots = remaining;
    }
    return transposed ? move(right) : move(left);
}

/**
 * @brief 二部グラフの最大マッチング（多始点BFS）
 */

#endif
