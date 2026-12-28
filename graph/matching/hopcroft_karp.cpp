#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_HOPCROFT_KARP_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_HOPCROFT_KARP_CPP

#include "../internal/bipartite_augment.cpp"

class HopcroftKarp {
    friend class BipartiteMatchingLexMin;

    struct EdgeList {
        vector<vector<pair<int, int>>> blocks;
        int count = 0;

        size_t size() const { return count; }

        void add(int a, int b) {
            if (blocks.empty() || blocks.back().size() == blocks.back().capacity()) {
                blocks.emplace_back();
                blocks.back().reserve(min(8192, max(count, 64)));
            }
            blocks.back().emplace_back(a, b);
            ++count;
        }
    };

    int l, r;
    EdgeList edges;
    vector<int> start, elist;
    vector<int> dist, bfs_order;
    bool dirty = true;

    void build_graph() {
        fill(start.begin(), start.end(), 0);
        elist.resize(edges.size());
        for (const auto& block : edges.blocks)
            for (auto edge : block) ++start[edge.first];
        for (int i = 1; i < l; ++i) start[i] += start[i - 1];
        start[l] = edges.size();
        for (auto b = edges.blocks.rbegin(); b != edges.blocks.rend(); ++b)
            for (auto it = b->rbegin(); it != b->rend(); ++it)
                elist[--start[it->first]] = it->second;
    }

    int initial_matching(const vector<int>& pos, const vector<int>& adj, vector<int>& other) {
        auto& left_degree = dist;
        vector<int> degree(r), leaves;
        leaves.reserve(min(l, r));
        for (int u = 0; u < l; ++u) {
            left_degree[u] = start[u + 1] - start[u];
            if (left_degree[u] == 1) leaves.push_back(u);
        }
        for (int v = 0; v < r; ++v) {
            degree[v] = pos[v + 1] - pos[v];
            if (degree[v] == 1) leaves.push_back(~v);
        }
        int count = 0;
        for (int next = 0; ; ) {
            int u, v;
            if (!leaves.empty()) {
                u = leaves.back();
                leaves.pop_back();
                if (u < 0) {
                    v = ~u;
                    if (degree[v] != 1) continue;
                    u = other[v];
                } else {
                    if (left_degree[u] != 1) continue;
                    int j = start[u];
                    while (degree[elist[j]] <= 0) ++j;
                    v = elist[j];
                }
            } else {
                while (next < l && left_degree[next] <= 0) ++next;
                if (next == l) break;
                u = next++;
                v = -1;
                for (int i = start[u]; i < start[u + 1]; ++i) {
                    int x = elist[i];
                    if (degree[x] > 0 && (v < 0 || degree[x] < degree[v])) v = x;
                }
            }
            match_left[u] = v;
            match_right[v] = u;
            ++count;
            left_degree[u] = degree[v] = 0;
            for (int i = start[u]; i < start[u + 1]; ++i) {
                int x = elist[i];
                other[x] ^= u;
                if (--degree[x] == 1) leaves.push_back(~x);
            }
            for (int i = pos[v]; i < pos[v + 1]; ++i) {
                int x = adj[i];
                if (--left_degree[x] == 1) leaves.push_back(x);
            }
        }
        return count;
    }

    bool augment_both(const vector<int>& pos, const vector<int>& adj,
                      const vector<int>& left, const vector<int>& right, long long& budget) {
        int head = 0, tail = 0, end = l, last = l;
        for (int u : left) {
            if (match_left[u] >= 0) continue;
            dist[u] = u;
            bfs_order[tail++] = u;
        }
        auto augment = [&](int a, int b) {
            int x = match_right[b];
            while (x >= 0) {
                int y = ~dist[x];
                match_left[x] = y;
                swap(x, match_right[y]);
            }
            do {
                match_right[b] = a;
                swap(b, match_left[a]);
                a = dist[a];
            } while (b >= 0);
            budget -= tail + (l - last);
            for (int i = 0; i < tail; ++i) dist[bfs_order[i]] = l;
            for (int i = last; i < l; ++i) dist[bfs_order[i]] = l;
            return true;
        };
        auto visit = [&](int y) {
            budget -= pos[y + 1] - pos[y];
            for (int i = pos[y]; i < pos[y + 1]; ++i) {
                int u = adj[i];
                if (dist[u] == l) {
                    dist[u] = ~y;
                    bfs_order[--last] = u;
                } else if (dist[u] >= 0) return augment(u, y);
            }
            return false;
        };
        for (int v : right)
            if (match_right[v] < 0 && visit(v)) return true;
        while (head < tail && last < end) {
            if (tail - head > end - last) {
                if (visit(match_left[bfs_order[--end]])) return true;
            } else {
                int u = bfs_order[head++];
                budget -= start[u + 1] - start[u];
                for (int i = start[u]; i < start[u + 1]; ++i) {
                    int v = elist[i], x = match_right[v];
                    if (x < 0 || dist[x] < 0) return augment(u, v);
                    if (dist[x] != l) continue;
                    dist[x] = u;
                    bfs_order[tail++] = x;
                }
            }
        }
        return false;
    }

    int matching_size() const {
        int count = 0;
        for (int v : match_left) count += v >= 0;
        return count;
    }

    static void check([[maybe_unused]] bool ok) {
#if defined(assert)
        assert(ok);
#elif defined(LOCAL)
        if (!ok) std::abort();
#endif
    }

    static int checked_size(int n) {
        check(n >= 0);
        return n;
    }

public:
    vector<int> match_left, match_right;

    explicit HopcroftKarp(int l, int r)
        : l(checked_size(l)), r(checked_size(r)), start(size_t(l) + 1), dist(l),
          bfs_order(l), match_left(l, -1), match_right(r, -1) {}

    void add_edge(int a, int b) {
        check(0 <= a && a < l && 0 <= b && b < r);
        check(edges.size() < (~0U >> 1));
        edges.add(a, b);
        dirty = true;
    }

    int max_matching() {
        int ret = matching_size();
        if (!dirty) return ret;
        build_graph();
        dirty = false;
        if (!ret) {
            auto [size, done] = graph_detail::greedy_matching(start, elist, match_left, match_right, bfs_order);
            if (done) return size;
            fill(match_left.begin(), match_left.end(), -1);
            fill(match_right.begin(), match_right.end(), -1);
        } else {
            if (ret == min(l, r)) return ret;
            vector<pair<int, int>> forest;
            for (int round = 0; round < 2; ++round) {
                int gain = graph_detail::augment_forest(start, elist, match_left, match_right, bfs_order, forest);
                ret += gain;
                if (!gain || ret == min(l, r)) return ret;
            }
        }
        vector<int> pos(size_t(r) + 1), adj(edges.size()), other(r);
        for (const auto& block : edges.blocks) {
            for (auto [u, v] : block) {
                ++pos[v];
                other[v] ^= u;
            }
        }
        int bound = 0, offset = 0;
        for (int& end : pos) {
            bound += end != 0;
            offset += end;
            end = offset;
        }
        for (const auto& block : edges.blocks)
            for (auto [u, v] : block) adj[--pos[v]] = u;
        bound = min(l, bound);
        if (!ret) ret = initial_matching(pos, adj, other);
        if (bound == ret) return ret;
        if (bound - ret <= 32) {
            vector<int> left, right;
            for (int u = 0; u < l; ++u)
                if (match_left[u] < 0 && start[u] < start[u + 1]) left.push_back(u);
            for (int v = 0; v < r; ++v)
                if (match_right[v] < 0 && pos[v] < pos[v + 1]) right.push_back(v);
            fill(dist.begin(), dist.end(), l);
            long long budget = elist.size() / 2;
            while (budget > 0 && ret < bound) {
                if (!augment_both(pos, adj, left, right, budget)) return ret;
                ++ret;
            }
        }
        graph_detail::BipartiteAugment search{l, r, start, elist, match_left, match_right, dist, bfs_order};
        return search.run(pos, adj, ret, bound);
    }

    pair<vector<int>, vector<int>> minimum_vertex_cover() {
        max_matching();
        vector<char> seen(l);
        int tail = 0;
        for (int i = 0; i < l; ++i) {
            if (match_left[i] >= 0) continue;
            seen[i] = true;
            bfs_order[tail++] = i;
        }
        for (int k = 0; k < tail; ++k) {
            int v = bfs_order[k];
            for (int i = start[v]; i < start[v + 1]; ++i) {
                int u = match_right[elist[i]];
                if (u < 0 || seen[u]) continue;
                seen[u] = true;
                bfs_order[tail++] = u;
            }
        }
        vector<int> left, right;
        left.reserve(l - tail);
        for (int i = 0; i < l; ++i) if (!seen[i]) left.push_back(i);
        for (int i = 0; i < r; ++i)
            if (match_right[i] >= 0 && seen[match_right[i]]) right.push_back(i);
        return {std::move(left), std::move(right)};
    }

    vector<pair<int, int>> get_pairs() const {
        vector<pair<int, int>> ret;
        ret.reserve(matching_size());
        for (int i = 0; i < l; ++i) {
            if (match_left[i] != -1) ret.emplace_back(i, match_left[i]);
        }
        return ret;
    }
};

#endif

/**
 * @brief Hopcroft-Karp法
 */
