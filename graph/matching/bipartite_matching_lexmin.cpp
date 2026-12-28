#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_BIPARTITE_MATCHING_LEXMIN_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_BIPARTITE_MATCHING_LEXMIN_CPP

#include "hopcroft_karp.cpp"

class BipartiteMatchingLexMin : private HopcroftKarp {
public:
    using HopcroftKarp::get_pairs;
    using HopcroftKarp::match_left;
    using HopcroftKarp::match_right;

    explicit BipartiteMatchingLexMin(int l, int r)
        : HopcroftKarp((assert(0 <= l && l < numeric_limits<int>::max() && r >= 0), l), r) {}

    void add_edge(int a, int b) {
        assert(0 <= a && a < l && 0 <= b && b < r);
        assert(l <= numeric_limits<int>::max() - r);
        assert(edges.size() < size_t(numeric_limits<int>::max()));
        HopcroftKarp::add_edge(a, b);
    }

    int max_matching() {
        bool changed = dirty;
        int size = HopcroftKarp::max_matching();
        if (!changed || size == 0) return size;

        vector<int> pos(size_t(r) + 1), from(edges.size()), active;
        for (int v : elist) ++pos[v];
        int sum = 0;
        for (int v = 0; v < r; ++v) {
            if (size < r && pos[v]) active.push_back(v);
            sum += pos[v];
            pos[v] = sum;
        }
        pos[r] = sum;
        for (int u = 0; u < l; ++u) {
            for (int j = start[u]; j < start[u + 1]; ++j) from[--pos[elist[j]]] = u;
        }

        vector<int> next(l);
        auto &seen = dist;
        fill(seen.begin(), seen.end(), -1);
        int last = l - 1;
        for (int i = 0; i < l; ++i) {
            int old = match_left[i];
            if (old < 0) continue;
            while (last > i && (match_left[last] >= 0 || start[last] == start[last + 1])) --last;
            int best = old;
            for (int j = start[i]; j < start[i + 1]; ++j) {
                int v = elist[j], u = match_right[v];
                if (u < 0 || u > i) best = min(best, v);
            }
            if (best == old && last <= i) continue;
            int head = 0, tail = 0, root = -1;
            auto visit = [&](int v) {
                for (int j = pos[v]; j < pos[v + 1] && from[j] > i; ++j) {
                    int u = from[j];
                    if (seen[u] == i) continue;
                    seen[u] = i;
                    next[u] = v;
                    if (match_left[u] < 0) {
                        root = u;
                        return;
                    }
                    bfs_order[tail++] = u;
                }
            };
            auto can_free = [&](int v) {
                int u = match_right[v];
                return u < 0 || seen[u] == i;
            };
            if (last > i || !can_free(best)) {
                visit(old);
                while (root < 0 && head < tail && (last > i || !can_free(best)))
                    visit(match_left[bfs_order[head++]]);
            }
            if (root < 0 && best == old) continue;
            if (root < 0 && !can_free(best)) {
                for (int v : active) {
                    if (match_right[v] < 0) visit(v);
                    if (can_free(best)) break;
                }
                while (head < tail && !can_free(best)) visit(match_left[bfs_order[head++]]);
                if (!can_free(best)) {
                    best = old;
                    for (int j = start[i]; j < start[i + 1]; ++j) {
                        int v = elist[j];
                        if (v < best && can_free(v)) best = v;
                    }
                    if (best == old) continue;
                }
            }
            match_left[i] = match_right[old] = -1;
            int u = root < 0 ? i : root;
            int v = root < 0 ? best : next[root];
            for (;;) {
                match_left[u] = v;
                swap(u, match_right[v]);
                if (u < 0) break;
                v = next[u];
            }
        }
        return size;
    }
};

#endif

/**
 * @brief 辞書順最小二部マッチング(Lexicographically Minimum Bipartite Matching)
 */
