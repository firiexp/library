#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_BIPARTITE_MATCHING_FOREST_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_BIPARTITE_MATCHING_FOREST_CPP

#include "../internal/bipartite_augment.cpp"

inline vector<int> bipartite_matching_forest(int l, int r, const vector<pair<int, int>>& edges) {
    assert(l >= 0 && r >= 0 && edges.size() <= (~0U >> 1));
#if defined(LOCAL) && !defined(NDEBUG)
    for (auto [a, b] : edges) assert(0 <= a && a < l && 0 <= b && b < r);
#endif
    vector<int> left(l, -1), right(r, -1);
    if (edges.empty()) return left;
    const bool flip = l < r;
    if (flip) {
        swap(l, r);
        swap(left, right);
    }
    const bool dense = edges.size() >= 4ULL * r;
    vector<pair<int, int>> state;
    vector<int> start(size_t(r) + 1);
    if (dense) {
        for (auto [a, b] : edges) ++start[flip ? a : b];
    } else {
        state.resize(l);
        for (auto [a, b] : edges) {
            if (flip) swap(a, b);
            auto& [degree, other] = state[a];
            ++degree;
            other ^= b;
            ++start[b];
        }
    }
    int bound = 0, offset = 0;
    for (int& end : start) {
        bound += end != 0;
        offset += end;
        end = offset;
    }
    vector<int> to(edges.size());
    for (auto it = edges.rbegin(); it != edges.rend(); ++it) {
        auto [a, b] = *it;
        if (flip) swap(a, b);
        to[--start[b]] = a;
    }
    vector<int> order;
    int count = 0;
    if (dense) {
        order.resize(r);
        auto [size, done] = graph_detail::greedy_matching(start, to, right, left, order);
        if (done) return flip ? std::move(right) : std::move(left);
        count = size;
    } else {
        int active = 0, top = -1;
        for (int i = 0; i < l; ++i) {
            int degree = state[i].first;
            active += degree > 0;
            if (degree == 1) {
                left[i] = top;
                top = i;
            }
        }
        int next = r;
        while (true) {
            int x, y;
            if (top >= 0) {
                x = top;
                top = left[x];
                left[x] = -1;
                auto [degree, other] = state[x];
                if (degree != 1) continue;
                y = other;
            } else {
                while (next > 0 && right[next - 1] >= 0) --next;
                if (!next) break;
                y = --next;
                x = -1;
                for (int i = start[y]; i < start[y + 1]; ++i) {
                    int u = to[i];
                    int d = state[u].first;
                    if (d > 0 && (x < 0 || d < state[x].first)) x = u;
                }
                if (x < 0) continue;
            }
            ++count;
            left[x] = y;
            right[y] = x;
            state[x].first = 0;
            for (int i = start[y]; i < start[y + 1]; ++i) {
                int u = to[i];
                auto& [degree, other] = state[u];
                other ^= y;
                if (--degree == 1) {
                    left[u] = top;
                    top = u;
                }
            }
        }
        bound = min(bound, active);
        if (count == bound) return flip ? std::move(right) : std::move(left);
    }
    order.resize(r);
    for (int round = 0; round < 3; ++round) {
        int gain = graph_detail::augment_forest(start, to, right, left, order, state);
        count += gain;
        if (!gain || count == bound) return flip ? std::move(right) : std::move(left);
    }
    vector<pair<int, int>>().swap(state);
    vector<int> pos(size_t(l) + 1), adj(edges.size());
    for (auto [u, v] : edges) ++pos[flip ? v : u];
    for (int i = 0; i < l; ++i) pos[i + 1] += pos[i];
    for (auto [u, v] : edges) {
        if (flip) swap(u, v);
        adj[--pos[u]] = v;
    }
    order.resize(l);
    vector<int> dist(l);
    graph_detail::BipartiteAugment search{l, r, pos, adj, left, right, dist, order};
    search.run(start, to, count, bound);
    return flip ? std::move(right) : std::move(left);
}

/**
 * @brief 二部グラフの最大マッチング（多始点BFS）
 */

#endif
