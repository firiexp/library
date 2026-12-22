#ifndef FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_K_SHORTEST_WALK_CPP
#define FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_K_SHORTEST_WALK_CPP

#include "../basic/edge.cpp"
#include "../../datastructure/heap/radixheap.cpp"

namespace k_shortest_walk_detail {
template <bool Radix, class T, class V>
auto make_queue(size_t capacity) {
    if constexpr (Radix) return RadixHeap<T, V>();
    else {
        using Entry = pair<T, V>;
        auto cmp = [](const Entry &a, const Entry &b) { return b.first < a.first; };
        vector<Entry> data;
        data.reserve(capacity);
        return priority_queue<Entry, vector<Entry>, decltype(cmp)>(cmp, std::move(data));
    }
}

constexpr size_t edge_threshold = 2048;

template <class T, class Edges, class Parent, class Fits>
void enumerate_small(int s, int k, size_t m, const vector<int> &order, vector<int> &root,
                     vector<T> &result, Edges for_each_arc, Parent parent, Fits fits) {
    struct Node {
        T delta;
        int to, left, right, rank;
    };
    vector<Node> heap;
    heap.reserve(m * 2 + 1);
    heap.push_back({T(0), 0, 0, 0, 0});
    auto meld = [&](auto &&self, int a, int b, bool copy) -> int {
        if (!a || !b) return a + b;
        if (heap[b].delta < heap[a].delta) swap(a, b);
        if (copy) {
            heap.push_back(heap[a]);
            a = int(heap.size()) - 1;
        }
        int r = self(self, heap[a].right, b, copy);
        auto &x = heap[a];
        x.right = r;
        if (heap[r].rank > heap[x.left].rank) swap(x.left, x.right);
        x.rank = 1 + heap[x.right].rank;
        return a;
    };
    for (int v : order) {
        int id = 0;
        for_each_arc(v, [&](T delta, int to) {
            heap.push_back({delta, to, 0, 0, 1});
            id = meld(meld, id, int(heap.size()) - 1, false);
        });
        root[v] = meld(meld, id, parent(v), true);
    }
    auto candidates = make_queue<false, T, int>(min(k, 1024) * 2);
    auto enqueue = [&](T base, int id) {
        if (id && fits(base, heap[id].delta)) candidates.emplace(base + heap[id].delta, id);
    };
    enqueue(result.front(), root[s]);
    while (!candidates.empty()) {
        auto [value, id] = candidates.top();
        candidates.pop();
        result.push_back(value);
        if (int(result.size()) == k) break;
        const auto &x = heap[id];
        enqueue(value - x.delta, x.left);
        enqueue(value - x.delta, x.right);
        enqueue(value, root[x.to]);
    }
}

template <bool Radix, class T>
vector<T> solve(int s, int t, int k, const vector<vector<edge<T>>> &g, vector<int> &reverse_start) {
    int n = g.size();
    size_t m = reverse_start[n];
    auto fits = [](T a, T b) {
#if defined(__SIZEOF_INT128__)
        if constexpr (is_same_v<T, __int128_t>) return b <= T(~__uint128_t(0) >> 1) - a;
        else if constexpr (is_same_v<T, __uint128_t>) return b <= ~T(0) - a;
        else
#endif
        if constexpr (numeric_limits<T>::is_integer) return b <= numeric_limits<T>::max() - a;
        else return true;
    };
    vector<pair<int, int>> reverse_edges(m);
    for (int v = 0; v < n; ++v) {
        for (int i = 0; i < (int)g[v].size(); ++i) {
            reverse_edges[--reverse_start[g[v][i].to]] = {v, i};
        }
    }
    vector<T> dist(n, T(0));
    vector<int> parent_edge(n, -1), order;
    {
        auto queue = make_queue<Radix, T, int>(min(m + 1, size_t(1024)));
        order.reserve(min(m + 1, size_t(n)));
        parent_edge[t] = -2;
        queue.emplace(T(0), t);
        while (!queue.empty()) {
            auto [value, v] = queue.top();
            queue.pop();
            if (value != dist[v]) continue;
            if (k == 1 && v == s) return {value};
            order.push_back(v);
            for (int ei = reverse_start[v]; ei < reverse_start[v + 1]; ++ei) {
                auto [u, i] = reverse_edges[ei];
                while (ei + 1 < reverse_start[v + 1] && reverse_edges[ei + 1].first == u) {
                    int j = reverse_edges[++ei].second;
                    if (g[u][j].cost < g[u][i].cost) i = j;
                }
                if (!fits(value, g[u][i].cost)) continue;
                T next = value + g[u][i].cost;
                if (parent_edge[u] != -1 && dist[u] <= next) continue;
                dist[u] = next;
                parent_edge[u] = i;
                queue.emplace(next, u);
            }
        }
    }
    if (parent_edge[s] == -1) return {};
    vector<pair<int, int>>().swap(reverse_edges);
    auto root = std::move(reverse_start);
    vector<T> result;
    result.reserve(min(k, 256));
    result.push_back(dist[s]);
    if (m == order.size() - 1) return result;

    auto for_each_arc = [&](int v, auto add) {
        for (int i = 0; i < int(g[v].size()); ++i) {
            const auto &e = g[v][i];
            if (i == parent_edge[v] || parent_edge[e.to] == -1 || !fits(e.cost, dist[e.to])) continue;
            T delta = e.cost + dist[e.to] - dist[v];
            add(delta, e.to);
        }
    };
    auto parent = [&](int v) { return parent_edge[v] < 0 ? 0 : root[g[v][parent_edge[v]].to]; };
    if constexpr (!Radix) {
        if (m < edge_threshold && m / 16 <= min(size_t(k), order.size())) {
            enumerate_small(s, k, m, order, root, result, for_each_arc, parent, fits);
            return result;
        }
    }

    struct Arc {
        T delta;
        int to, owner;
    };
    struct PathNode {
        int up, depth, begin, end, jump, block_min, suffix_min;
        bool sorted;
    };
    size_t extra = m - (order.size() - 1);
    vector<Arc> arcs;
    arcs.reserve(extra);
    vector<PathNode> paths;
    paths.reserve(min(order.size(), extra) + 1);
    paths.emplace_back();
    auto better = [&](int a, int b) {
        if (!a) return b;
        if (!b) return a;
        return arcs[paths[b].begin].delta < arcs[paths[a].begin].delta ? b : a;
    };
    for (int v : order) {
        int up = parent(v);
        if (g[v].size() == 1 && parent_edge[v] == 0) {
            root[v] = up;
            continue;
        }
        int id = paths.size(), begin = arcs.size();
        for_each_arc(v, [&](T delta, int to) { arcs.push_back({delta, to, id}); });
        int end = arcs.size();
        if (begin == end) {
            root[v] = up;
            continue;
        }
        auto first = arcs.begin() + begin;
        bool sorted = end - begin >= 16 && is_sorted(first, arcs.end(),
            [](const Arc &a, const Arc &b) { return a.delta < b.delta; });
        if (!sorted && end - begin > 1) {
            make_heap(first, arcs.end(), [](const Arc &a, const Arc &b) { return b.delta < a.delta; });
        }
        paths.push_back({up, paths[up].depth + 1, begin, end, up, id, id, sorted});
        auto &p = paths[id];
        int mid = paths[up].jump;
        int last = paths[mid].jump;
        if (mid && paths[up].depth - paths[mid].depth == paths[mid].depth - paths[last].depth) {
            p.jump = last;
            p.block_min = better(id, better(paths[up].block_min, paths[mid].block_min));
        }
        p.suffix_min = better(id, paths[up].suffix_min);
        root[v] = id;
    }

    if (!root[s]) return result;
    if (arcs.size() == 1) {
        const auto &e = arcs.front();
        while (int(result.size()) < k && fits(result.back(), e.delta)) {
            result.push_back(result.back() + e.delta);
            if (!root[e.to]) break;
        }
        return result;
    }
    vector<T>().swap(dist);
    vector<int>().swap(order);
    vector<int>().swap(parent_edge);
    auto minimum = [&](int v, int stop) {
        if (!stop) return paths[v].suffix_min;
        int best = 0;
        while (v != stop) {
            const auto &p = paths[v];
            if (paths[p.jump].depth >= paths[stop].depth) {
                best = better(best, p.block_min);
                v = p.jump;
            } else {
                best = better(best, v);
                v = p.up;
            }
        }
        return best;
    };
    struct Choice {
        int from, stop;
    };
    auto candidates = make_queue<Radix, T, Choice>(min(k, 256) * 3);
    auto enqueue = [&](T base, int pos, Choice pick) {
        if (fits(base, arcs[pos].delta)) candidates.emplace(base + arcs[pos].delta, pick);
    };
    auto extend = [&](T base, int from, int stop) {
        if (from == stop) return;
        int v = minimum(from, stop);
        enqueue(base, paths[v].begin, {from, stop});
    };
    extend(result.front(), root[s], 0);
    while (!candidates.empty()) {
        auto [value, pick] = candidates.top();
        candidates.pop();
        result.push_back(value);
        if (int(result.size()) == k) break;
        int pos = pick.from ? paths[minimum(pick.from, pick.stop)].begin : pick.stop;
        const auto &e = arcs[pos];
        T base = value - e.delta;
        const auto &p = paths[e.owner];
        if (pick.from) {
            extend(base, pick.from, e.owner);
            extend(base, p.up, pick.stop);
        }
        if (p.sorted) {
            if (pos + 1 < p.end) enqueue(base, pos + 1, {0, pos + 1});
        } else if (pos - p.begin < (p.end - p.begin) / 2) {
            int child = pos + (pos - p.begin) + 1;
            enqueue(base, child, {0, child});
            if (child + 1 < p.end) enqueue(base, child + 1, {0, child + 1});
        }
        extend(value, root[e.to], 0);
    }
    return result;
}

}

template <class T>
vector<T> k_shortest_walk(int s, int t, int k, const vector<vector<edge<T>>> &g) {
    int n = (int)g.size();
    assert(0 <= s && s < n && 0 <= t && t < n && k >= 0);
    if (k == 0) return {};
    vector<int> reverse_start(size_t(n) + 1);
    size_t m = 0;
    for (int v = 0; v < n; ++v) {
        assert(g[v].size() < size_t(numeric_limits<int>::max()) - m);
        m += g[v].size();
        for (const auto &e : g[v]) {
            assert(0 <= e.to && e.to < n);
            if constexpr (!is_same_v<T, bool>) assert(e.cost >= 0);
            ++reverse_start[e.to];
        }
    }
    if (s == t && (k == 1 || g[s].empty())) return {T(0)};
    if (s != t && (g[s].empty() || !reverse_start[t])) return {};
    for (int v = 0; v < n; ++v) reverse_start[v + 1] += reverse_start[v];
    if constexpr (is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8) {
        if (m >= k_shortest_walk_detail::edge_threshold || k >= 4096) {
            return k_shortest_walk_detail::solve<true>(s, t, k, g, reverse_start);
        }
    }
    return k_shortest_walk_detail::solve<false>(s, t, k, g, reverse_start);
}

template <class T>
vector<T> k_shortest_walk_reachable(int s, int t, int k, const vector<vector<edge<T>>> &g) {
    int n = (int)g.size();
    assert(0 <= s && s < n && 0 <= t && t < n && k >= 0);
    if (k == 0) return {};
    if (g[s].empty()) return s == t ? vector<T>{T(0)} : vector<T>{};
    vector<int> id(n, -1), vertices;
    vertices.reserve(n);
    vertices.push_back(s);
    id[s] = 0;
    for (int i = 0; i < (int)vertices.size() && (int)vertices.size() < n; ++i) {
        for (const auto &e : g[vertices[i]]) {
            assert(0 <= e.to && e.to < n);
            if constexpr (!is_same_v<T, bool>) assert(e.cost >= 0);
            if (id[e.to] != -1) continue;
            id[e.to] = vertices.size();
            vertices.push_back(e.to);
        }
    }
    if (id[t] == -1) return {};
    if ((int)vertices.size() == n) return k_shortest_walk(s, t, k, g);

    vector<vector<edge<T>>> subgraph(vertices.size());
    for (int i = 0; i < (int)vertices.size(); ++i) {
        const auto &edges = g[vertices[i]];
        subgraph[i].reserve(edges.size());
        for (const auto &e : edges) subgraph[i].emplace_back(id[e.to], e.cost);
    }
    return k_shortest_walk(0, id[t], k, subgraph);
}

#endif

/**
 * @brief K番目の最短ウォーク
 */
