#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_HOPCROFT_KARP_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_HOPCROFT_KARP_CPP

class HopcroftKarp {
    friend class BipartiteMatchingLexMin;

    int l, r;
    vector<pair<int, int>> edges;
    vector<int> start, elist;
    vector<int> dist, bfs_order;
    int terminal_depth;
    bool dirty = true;

    void build_graph() {
        start.assign(l + 1, 0);
        elist.resize(edges.size());
        for (auto edge : edges) ++start[edge.first];
        for (int i = 1; i < l; ++i) start[i] += start[i - 1];
        start[l] = edges.size();
        for (auto it = edges.rbegin(); it != edges.rend(); ++it)
            elist[--start[it->first]] = it->second;
    }

    int greedy_match() {
        int count = 0;
        for (int v = 0; v < l; ++v) {
            if (match_left[v] != -1) continue;
            for (int ei = start[v]; ei < start[v + 1]; ++ei) {
                int to = elist[ei];
                if (match_right[to] != -1) continue;
                match_left[v] = to;
                match_right[to] = v;
                ++count;
                break;
            }
        }
        return count;
    }

    bool has_left_leaf() const {
        for (int v = 0; v < l; ++v) {
            if (start[v + 1] - start[v] == 1) return true;
        }
        return false;
    }

    int peel_leaves() {
        vector<int> right_start(r + 1), left_degree(l), right_degree(r), leaves;
        for (auto [u, v] : edges) ++right_start[v + 1];
        for (int v = 0; v < r; ++v) {
            right_degree[v] = right_start[v + 1];
            right_start[v + 1] += right_start[v];
            if (right_degree[v] == 1) leaves.push_back(l + v);
        }
        for (int u = 0; u < l; ++u) {
            left_degree[u] = start[u + 1] - start[u];
            if (left_degree[u] == 1) leaves.push_back(u);
        }
        fill(match_left.begin(), match_left.end(), -1);
        fill(match_right.begin(), match_right.end(), -1);
        vector<int> right_edges(edges.size());
        auto cursor = right_start;
        for (auto [u, v] : edges) right_edges[cursor[v]++] = u;
        int count = 0;
        for (size_t i = 0; i < leaves.size(); ++i) {
            int vertex = leaves[i], u = -1, v = -1;
            if (vertex < l) {
                u = vertex;
                if (match_left[u] != -1 || left_degree[u] != 1) continue;
                for (int j = start[u]; j < start[u + 1]; ++j) {
                    if (match_right[elist[j]] == -1) { v = elist[j]; break; }
                }
            } else {
                v = vertex - l;
                if (match_right[v] != -1 || right_degree[v] != 1) continue;
                for (int j = right_start[v]; j < right_start[v + 1]; ++j) {
                    if (match_left[right_edges[j]] == -1) { u = right_edges[j]; break; }
                }
            }
            match_left[u] = v;
            match_right[v] = u;
            ++count;
            for (int j = start[u]; j < start[u + 1]; ++j) {
                int w = elist[j];
                if (match_right[w] == -1 && --right_degree[w] == 1) leaves.push_back(l + w);
            }
            for (int j = right_start[v]; j < right_start[v + 1]; ++j) {
                int w = right_edges[j];
                if (match_left[w] == -1 && --left_degree[w] == 1) leaves.push_back(w);
            }
        }
        return count + greedy_match();
    }

    int collect_free_roots() {
        int count = 0;
        for (int v = 0; v < l; ++v) {
            if (match_left[v] == -1 && start[v] < start[v + 1]) bfs_order[count++] = v;
        }
        return count;
    }

    bool build_layers(int root_count) {
        int head = 0, tail = root_count;
        fill(dist.begin(), dist.end(), l);
        for (int i = 0; i < root_count; ++i) dist[bfs_order[i]] = 0;
        terminal_depth = l + 1;
        while (head < tail) {
            int v = bfs_order[head++];
            for (int ei = start[v]; ei < start[v + 1]; ++ei) {
                int to = elist[ei];
                int u = match_right[to];
                if (u == -1) {
                    terminal_depth = dist[v] + 1;
                    return true;
                }
                if (dist[u] != l) continue;
                dist[u] = dist[v] + 1;
                bfs_order[tail++] = u;
            }
        }
        return false;
    }

    bool dfs(int v, int depth = 1) {
        dist[v] = -1;
        if (depth >= terminal_depth) {
            for (int ei = start[v]; ei < start[v + 1]; ++ei) {
                int to = elist[ei];
                if (match_right[to] != -1) continue;
                match_left[v] = to;
                match_right[to] = v;
                return true;
            }
            if (depth >= 2LL * terminal_depth) return false;
        }
        for (int ei = start[v]; ei < start[v + 1]; ++ei) {
            int to = elist[ei];
            int u = match_right[to];
            if (u == -1 || min(dist[u], terminal_depth) != min(depth, terminal_depth)) continue;
            if (!dfs(u, depth + 1)) continue;
            match_left[v] = to;
            match_right[to] = v;
            return true;
        }
        return false;
    }

public:
    vector<int> match_left, match_right;

    explicit HopcroftKarp(int l, int r) : l(l), r(r), start(l + 1), dist(l), bfs_order(l), match_left(l, -1), match_right(r, -1) {
        int n = min(l, r);
        if (n > 1) edges.reserve(1U << (32 - __builtin_clz(n - 1)));
    }

    void add_edge(int a, int b) {
        edges.emplace_back(a, b);
        dirty = true;
    }

    int max_matching() {
        int ret = 0;
        for (int v : match_left) if (v != -1) ++ret;
        if (!dirty) return ret;
        build_graph();
        bool initial = ret == 0;
        if (initial) ret = greedy_match();
        int root_count = collect_free_roots();
        if (initial && root_count && ret < r && has_left_leaf()) {
            ret = peel_leaves();
            root_count = collect_free_roots();
        }
        while (root_count && ret < r && build_layers(root_count)) {
            int remaining = 0;
            for (int i = 0; i < root_count; ++i) {
                int v = bfs_order[i];
                if (dfs(v)) ++ret;
                else bfs_order[remaining++] = v;
            }
            root_count = remaining;
        }
        dirty = false;
        return ret;
    }

    pair<vector<int>, vector<int>> minimum_vertex_cover() {
        max_matching();
        vector<char> seen_left(l), seen_right(r);
        queue<int> q;
        for (int i = 0; i < l; ++i) {
            if (match_left[i] != -1) continue;
            seen_left[i] = true;
            q.push(i);
        }
        while (!q.empty()) {
            int v = q.front();
            q.pop();
            for (int ei = start[v]; ei < start[v + 1]; ++ei) {
                int to = elist[ei];
                if (to == match_left[v] || seen_right[to]) continue;
                seen_right[to] = true;
                int u = match_right[to];
                if (u != -1 && !seen_left[u]) {
                    seen_left[u] = true;
                    q.push(u);
                }
            }
        }
        vector<int> left, right;
        for (int i = 0; i < l; ++i) if (!seen_left[i]) left.push_back(i);
        for (int i = 0; i < r; ++i) if (seen_right[i]) right.push_back(i);
        return {move(left), move(right)};
    }

    vector<pair<int, int>> get_pairs() const {
        vector<pair<int, int>> ret;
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
