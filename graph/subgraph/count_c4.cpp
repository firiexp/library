#ifndef FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_COUNT_C4_CPP
#define FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_COUNT_C4_CPP

namespace count_c4_detail {

template<class Arc, class Make, class Process>
vector<Arc> for_each_root(int n, const vector<pair<int, int>>& edges, Make make, Process process) {
    vector<int> rank(n), start(n + 1), end(n + 1);
    for (auto [u, v] : edges) {
        assert(0 <= u && u < n && 0 <= v && v < n && u != v);
        ++rank[u];
        ++rank[v];
    }
    for (int d : rank) {
        assert(d < n);
        ++end[d + 1];
    }
    partial_sum(end.begin(), end.end(), end.begin());
    for (int& d : rank) {
        int r = end[d]++;
        start[r + 1] = d;
        d = r;
    }
    partial_sum(start.begin(), start.end(), start.begin());
    end = start;
    vector<pair<int, int>> arcs(start[n]);
    for (int i = 0; i < (int)edges.size(); ++i) {
        auto [a, b] = edges[i];
        int u = rank[a], v = rank[b];
        arcs[end[u]++] = {v, i};
        arcs[end[v]++] = {u, i};
    }

    end = start;
    vector<Arc> adj(start[n]);
    for (int u = 0; u < n; ++u) {
        if (start[u] < end[u]) {
            process(u, [&](auto visit) {
                for (int i = start[u]; i < end[u]; ++i) {
                    int v = adj[i].to;
                    visit(adj[i], adj.data() + start[v], adj.data() + end[v]);
                }
            });
        }
        for (int i = start[u]; i < start[u + 1]; ++i) {
            auto [v, id] = arcs[i];
            adj[end[v]++] = make(u, id);
        }
    }
    return adj;
}

}

inline long long count_c4(int n, const vector<pair<int, int>>& edges) {
    assert(n >= 0);
    if (edges.size() < 4) return 0;
    struct Arc { int to; };
    vector<int> paths(n), last_root(n, -1);
    long long total = 0;
    auto make = [](int v, int) { return Arc{v}; };
    count_c4_detail::for_each_root<Arc>(n, edges, make, [&](int u, auto visit_paths) {
        visit_paths([&](Arc, const Arc* it, const Arc* last) {
            for (; it != last; ++it) {
                int w = it->to;
                if (last_root[w] != u) {
                    last_root[w] = u;
                    paths[w] = 0;
                }
                total += paths[w]++;
            }
        });
    });
    return total;
}

inline vector<long long> count_c4_per_edge(int n, const vector<pair<int, int>>& edges) {
    assert(n >= 0);
    int m = edges.size();
    if (m < 4) return vector<long long>(m);
    vector<int> group(m), mult;
    vector<pair<int, int>> simple;
    simple.reserve(m);
    mult.reserve(m);
    {
        vector<int> head(n, -1), next(m), last(n, -1);
        for (int i = 0; i < m; ++i) {
            auto [u, v] = edges[i];
            assert(0 <= u && u < n && 0 <= v && v < n && u != v);
            if (u > v) swap(u, v);
            next[i] = head[u];
            head[u] = i;
        }
        for (int u = 0; u < n; ++u) {
            int first = simple.size();
            for (int i = head[u]; i != -1; i = next[i]) {
                int v = max(edges[i].first, edges[i].second);
                if (last[v] < first) {
                    last[v] = simple.size();
                    simple.emplace_back(u, v);
                    mult.push_back(0);
                }
                group[i] = last[v];
                ++mult[group[i]];
            }
        }
    }
    if (simple.size() < 4) return vector<long long>(m);

    struct Arc {
        int to, id;
        long long count;
        int weight() const { return 1; }
    };
    struct MultiArc : Arc {
        int multiplicity;
        int weight() const { return multiplicity; }
    };
    vector<long long> count;
    auto run = [&](auto make) {
        using Step = decltype(make(0, 0));
        vector<long long> paths(n);
        vector<int> last_root(n, -1);
        auto adj = count_c4_detail::for_each_root<Step>(n, simple, make, [&](int u, auto visit_paths) {
            visit_paths([&](const Step& first, const Step* it, const Step* last) {
                long long a = first.weight();
                for (; it != last; ++it) {
                    int w = it->to;
                    if (last_root[w] != u) {
                        last_root[w] = u;
                        paths[w] = 0;
                    }
                    paths[w] += a * it->weight();
                }
            });
            visit_paths([&](Step& first, Step* it, Step* last) {
                long long a = first.weight(), sum = 0;
                for (; it != last; ++it) {
                    long long b = it->weight();
                    long long others = paths[it->to] - a * b;
                    sum += others * b;
                    it->count += others * a;
                }
                first.count += sum;
            });
        });
        count.resize(simple.size());
        for (const auto& a : adj) count[a.id] += a.count;
    };
    if (simple.size() == edges.size()) {
        run([](int v, int id) { return Arc{v, id, 0}; });
    } else {
        run([&](int v, int id) { return MultiArc{{v, id, 0}, mult[id]}; });
    }
    vector<long long> answer(m);
    for (int i = 0; i < m; ++i) answer[i] = count[group[i]];
    return answer;
}

/**
 * @brief 無向グラフの長さ4の閉路数
 */

#endif
