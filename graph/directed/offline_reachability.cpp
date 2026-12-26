#ifndef FIRIEXP_LIBRARY_GRAPH_DIRECTED_OFFLINE_REACHABILITY_CPP
#define FIRIEXP_LIBRARY_GRAPH_DIRECTED_OFFLINE_REACHABILITY_CPP

#include "scc.cpp"

namespace reachability_detail {
using DAG = graph_detail::BlockList<int>;

inline int cover(const DAG &dag, vector<int> &path, int limit) {
    int count = int(dag.size());
    int paths = 0;
    for (int v = 0; v < count; ++v) {
        if (path[v] < 0) path[v] = paths++;
        if (paths == limit) return limit;
        for (int u : dag[v]) {
            if (path[u] >= 0) continue;
            path[u] = path[v];
            break;
        }
    }
    return paths;
}

inline vector<char> solve(const DAG &dag, const vector<int> &scc, const vector<pair<int, int>> &queries) {
    int count = int(dag.size());
    if (count == 1) return vector<char>(queries.size(), 1);
    vector<char> answer(queries.size());
    vector<int> sources(count, -1), targets(count, -1), pending;
    int ns = 0, nt = 0;
    {
        vector<pair<int, int>> span(count);
        for (int v = count - 1; v >= 0; --v) {
            int end = v, last = v;
            for (int u : dag[v]) {
                if (u <= end + 1) end = max(end, span[u].first);
                last = max(last, span[u].second);
            }
            span[v] = {end, last};
        }
        pending.reserve(queries.size());
        for (int i = 0; i < (int)queries.size(); ++i) {
            auto [u, v] = queries[i];
            int s = scc[u], t = scc[v];
            if (s > t || span[s].second < t) continue;
            if (t <= span[s].first) {
                answer[i] = 1;
                continue;
            }
            pending.push_back(i);
            if (sources[s] == -1) sources[s] = ns++;
            if (targets[t] == -1) targets[t] = nt++;
        }
    }
    int k = min(ns, nt);
    if (k == 0) return answer;
    constexpr int wide = 4;
    int batches = (k - 1) / (64 * wide) + 1;
    vector<int> next(queries.size());
    if (batches > 1) {
        vector<int> path(count, -1);
        int paths = cover(dag, path, batches);
        if (paths < batches) {
            vector<int> head(paths, -1);
            for (int i : pending) {
                int p = path[scc[queries[i].second]];
                next[i] = head[p];
                head[p] = i;
            }
            auto &first = sources;
            for (int p = 0; p < paths; ++p) {
                if (head[p] < 0) continue;
                for (int v = count - 1; v >= 0; --v) {
                    int x = path[v] == p ? v : count;
                    for (int u : dag[v]) x = min(x, first[u]);
                    first[v] = x;
                }
                for (int i = head[p]; i >= 0; i = next[i]) {
                    auto [s, t] = queries[i];
                    answer[i] = first[scc[s]] <= scc[t];
                }
            }
            return answer;
        }
    }
    bool forward = ns <= nt;
    auto &group = forward ? sources : targets;
    vector<int> component(k), head(k, -1);
    int index = 0;
    for (int v = 0; v < count; ++v)
        if (group[v] != -1) component[group[v] = index++] = v;
    auto propagate = [&](auto zero) {
        using Mask = decltype(zero);
        constexpr int words = Mask{}.size(), width = 64 * words;
        vector<int> boundary((k - 1) / width + 1, forward ? 0 : count);
        for (int i : pending) {
            auto [u, v] = queries[i];
            int s = scc[u], t = scc[v];
            int id = group[forward ? s : t];
            next[i] = head[id];
            head[id] = i;
            if (forward) boundary[id / width] = max(boundary[id / width], t);
            else boundary[id / width] = min(boundary[id / width], s);
        }
        vector<Mask> mask(count);
        for (int begin = 0; begin < k;) {
            int end = begin + min(width, k - begin);
            int lo = forward ? component[begin] : boundary[begin / width];
            int hi = forward ? boundary[begin / width] : component[end - 1];
            fill(mask.begin() + lo, mask.begin() + hi + 1, zero);
            for (int id = begin; id < end; ++id)
                mask[component[id]][(id - begin) / 64] = 1ULL << (id % 64);
            if (forward) {
                for (int v = lo; v <= hi; ++v) {
                    auto x = mask[v];
                    if (x == zero) continue;
                    for (int u : dag[v]) {
                        if (u > hi) break;
                        for (int j = 0; j < words; ++j) mask[u][j] |= x[j];
                    }
                }
            } else {
                for (int v = hi; v >= lo; --v) {
                    auto x = mask[v];
                    for (int u : dag[v]) {
                        if (u > hi) break;
                        for (int j = 0; j < words; ++j) x[j] |= mask[u][j];
                    }
                    mask[v] = x;
                }
            }
            for (int id = begin; id < end; ++id) {
                for (int i = head[id]; i != -1; i = next[i]) {
                    auto [u, v] = queries[i];
                    answer[i] = (mask[scc[forward ? v : u]][(id - begin) / 64] >> (id % 64)) & 1;
                }
            }
            begin = end;
        }
    };
    if (batches == 1) propagate(array<unsigned long long, 1>{});
    else propagate(array<unsigned long long, wide>{});
    return answer;
}
}

inline vector<char> offline_reachability(int n, const vector<pair<int, int>> &edges,
                                  const vector<pair<int, int>> &queries) {
    assert(n >= 0 && edges.size() <= size_t(numeric_limits<int>::max()));
    assert(queries.size() <= size_t(numeric_limits<int>::max()));
    if (queries.empty()) return {};
    [[maybe_unused]] auto valid = [n](auto e) {
        return 0 <= e.first && e.first < n && 0 <= e.second && e.second < n;
    };
    assert(all_of(edges.begin(), edges.end(), valid));
    assert(all_of(queries.begin(), queries.end(), valid));
    if (edges.empty() || n < 2) {
        vector<char> answer(queries.size());
        for (int i = 0; i < (int)queries.size(); ++i) {
            auto [u, v] = queries[i];
            answer[i] = u == v;
        }
        return answer;
    }
    vector<int> scc;
    graph_detail::BlockList<int> dag;
    scc_detail::condense(n, edges, scc, dag);
    return reachability_detail::solve(dag, scc, queries);
}

#endif

/**
 * @brief 有向グラフの一括到達判定
 */
