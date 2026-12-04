#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_BIPARTITE_MATCHING_LEXMIN_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_BIPARTITE_MATCHING_LEXMIN_CPP

#include "hopcroft_karp.cpp"

class BipartiteMatchingLexMin : private HopcroftKarp {
public:
    using HopcroftKarp::HopcroftKarp;
    using HopcroftKarp::add_edge;
    using HopcroftKarp::get_pairs;
    using HopcroftKarp::match_left;
    using HopcroftKarp::match_right;

    int max_matching() {
        bool changed = dirty;
        int size = HopcroftKarp::max_matching();
        if (!changed || size == 0) return size;
        int source = l + r, sink = source + 1;
        vector<vector<int>> reverse(sink + 1);
        vector<int> next(sink + 1), queue;
        vector<pair<int, int>> added;
        for (int i = 0; i < l; ++i) {
            if (match_left[i] == -1) continue;
            for (auto &edges : reverse) edges.clear();
            auto edge = [&](int u, int v) { reverse[v].push_back(u); };
            for (int u = i; u < l; ++u) {
                if (match_left[u] == -1) edge(source, u);
                else edge(u, source);
                for (int ei = start[u]; ei < start[u + 1]; ++ei) {
                    int v = elist[ei], w = l + v;
                    if (match_left[u] == v) edge(w, u);
                    else edge(u, w);
                }
            }
            for (int v = 0; v < r; ++v) {
                if (match_right[v] == -1) edge(l + v, sink);
                else edge(sink, l + v);
            }
            next.assign(sink + 1, -1);
            next[i] = i;
            queue.clear();
            queue.push_back(i);
            for (int k = 0; k < (int)queue.size(); ++k) {
                int v = queue[k];
                for (int u : reverse[v]) {
                    if (next[u] != -1) continue;
                    next[u] = v;
                    queue.push_back(u);
                }
            }
            int chosen = source;
            if (next[source] == -1) {
                chosen = l + match_left[i];
                for (int ei = start[i]; ei < start[i + 1]; ++ei) {
                    int w = l + elist[ei];
                    if (w < chosen && next[w] != -1) chosen = w;
                }
            }
            if (chosen == l + match_left[i]) continue;
            added.clear();
            int u = i, v = chosen;
            do {
                if (u < l && l <= v && v < source) added.emplace_back(u, v - l);
                if (l <= u && u < source && v < l) match_right[u - l] = match_left[v] = -1;
                u = v;
                v = next[u];
            } while (u != i);
            for (auto [a, b] : added) {
                match_left[a] = b;
                match_right[b] = a;
            }
        }
        return size;
    }
};

#endif

/**
 * @brief 辞書順最小二部マッチング(Lexicographically Minimum Bipartite Matching)
 */
