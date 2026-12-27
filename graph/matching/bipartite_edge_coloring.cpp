#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_BIPARTITE_EDGE_COLORING_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_BIPARTITE_EDGE_COLORING_CPP

namespace bipartite_edge_coloring_detail {

struct RegularGraph {
    int n;
    vector<pair<int, int>> edges;
    vector<int> color, pending, extra;
    vector<pair<int, int>> mate;
    vector<char> side;

    explicit RegularGraph(int n) : n(n), pending(2 * n, -1), extra(n) {
        iota(extra.begin(), extra.end(), 0);
    }

    void split(const int *ids, int m, int offset = 0, int count = 0) {
        mate.resize(m + count);
        side.assign(m + count, 2);
        auto add = [&](int i, int u, int v) {
            int &a = pending[u], &b = pending[n + v];
            if (a < 0) a = i;
            else {
                mate[a].first = i;
                mate[i].first = a;
                a = -1;
            }
            if (b < 0) b = i;
            else {
                mate[b].second = i;
                mate[i].second = b;
                b = -1;
            }
        };
        for (int i = 0; i < m; ++i) {
            auto [u, v] = edges[ids[i]];
            add(i, u, v);
        }
        for (int i = 0; i < count; ++i) add(m + i, extra[offset + i], extra[offset + i]);
        for (int i = 0; i < m + count; ++i) {
            if (side[i] != 2) continue;
            int j = i;
            do {
                side[j] = 0;
                j = mate[j].first;
                side[j] = 1;
                j = mate[j].second;
            } while (j != i);
        }
    }

    static int partition_edges(int *ids, int m, const char *side, int keep) {
        int cut = 0;
        for (int i = 0; i < m; ++i) {
            if (side[i] != keep) swap(ids[cut++], ids[i]);
        }
        return cut;
    }

    void remove_matching(int *ids, int degree, int match_color) {
        int m = n * degree;
        long long power = 1;
        while (power < m) power *= 2;
        long long q = power / degree, r = power % degree;
        int cut = m, dummy_cut = n;
        while (power > 1) {
            int a = q % 2 ? 0 : cut, len = q % 2 ? cut : m - cut;
            int b = r % 2 ? 0 : dummy_cut, count = r % 2 ? dummy_cut : n - dummy_cut;
            if (len || count) {
                split(ids + a, len, b, count);
                int ones = 0;
                for (int i = 0; i < count; ++i) ones += side[len + i];
                int keep = ones < count - ones;
                cut = a + partition_edges(ids + a, len, side.data(), keep);
                dummy_cut = b + partition_edges(extra.data() + b, count, side.data() + len, keep);
            }
            q /= 2;
            r /= 2;
            power /= 2;
        }
        for (int i = cut; i < m; ++i) color[ids[i]] = match_color;
    }

    void paint_parallel(int degree) {
        vector<int> head(n * n, -1), count(n * n);
        for (int i = 0; i < int(edges.size()); ++i) {
            auto [u, v] = edges[i];
            int k = u * n + v;
            color[i] = head[k];
            head[k] = i;
            ++count[k];
        }
        vector<int> match(n, -1), open(n);
        iota(open.begin(), open.end(), 0);
        vector<char> seen(n);
        auto augment = [&](auto &&self, int u) -> bool {
            if (seen[u]) return false;
            seen[u] = true;
            for (int v = 0; v < n; ++v) {
                if (!count[u * n + v]) continue;
                if (match[v] < 0 || self(self, match[v])) {
                    match[v] = u;
                    return true;
                }
            }
            return false;
        };
        for (int first = 0; first < degree;) {
            for (int u : open) {
                fill(seen.begin(), seen.end(), false);
                [[maybe_unused]] bool found = augment(augment, u);
                assert(found);
            }
            open.clear();
            int width = degree - first;
            for (int v = 0; v < n; ++v) width = min(width, count[match[v] * n + v]);
            for (int v = 0; v < n; ++v) {
                int k = match[v] * n + v;
                for (int i = 0; i < width; ++i) {
                    int id = head[k];
                    head[k] = color[id];
                    color[id] = first + i;
                }
                count[k] -= width;
                if (!count[k]) {
                    open.push_back(match[v]);
                    match[v] = -1;
                }
            }
            first += width;
        }
    }

    void paint(int *ids, int degree, int first) {
        if (degree % 2) {
            remove_matching(ids, degree, first + degree - 1);
            --degree;
        }
        int m = degree * n;
        split(ids, m);
        if (degree == 2) {
            for (int i = 0; i < m; ++i) color[ids[i]] = first + side[i];
            return;
        }
        partition_edges(ids, m, side.data(), 1);
        paint(ids, degree / 2, first);
        int power = 1;
        while (power < degree / 2) power *= 2;
        int middle = first + degree - power;
        if (power > degree / 2) {
            int cut = 0;
            for (int i = 0; i < m / 2; ++i) {
                if (color[ids[i]] < middle) swap(ids[cut++], ids[i]);
            }
        }
        paint(ids + n * (degree - power), power, middle);
    }
};

}

inline pair<int, vector<int>> bipartite_edge_coloring(int l, int r, const vector<pair<int, int>> &edges) {
    if (edges.empty()) return {0, {}};
    vector<int> left(l), right(r);
    int delta = 0;
    for (auto [u, v] : edges) {
        delta = max(delta, ++left[u]);
        delta = max(delta, ++right[v]);
    }
    if (delta == 1) return {1, vector<int>(edges.size())};
    if (delta == int(edges.size())) {
        vector<int> color(delta);
        iota(color.begin(), color.end(), 0);
        return {delta, std::move(color)};
    }
    auto pack = [&](vector<int> &group) {
        vector<int> load;
        for (int &degree : group) {
            if (!degree) continue;
            if (load.empty() || degree > delta - load.back()) load.push_back(0);
            load.back() += degree;
            degree = int(load.size()) - 1;
        }
        return load;
    };
    auto left_load = pack(left);
    auto right_load = pack(right);
    int n = max(left_load.size(), right_load.size());
    left_load.resize(n);
    right_load.resize(n);
    bipartite_edge_coloring_detail::RegularGraph graph(n);
    graph.edges.reserve(size_t(n) * delta);
    for (auto [u, v] : edges) graph.edges.emplace_back(left[u], right[v]);
    for (int u = 0, v = 0; u < n && v < n;) {
        if (left_load[u] == delta) ++u;
        else if (right_load[v] == delta) ++v;
        else {
            graph.edges.emplace_back(u, v);
            ++left_load[u];
            ++right_load[v];
        }
    }
    graph.color.resize(graph.edges.size());
    if (n <= delta / n / n) {
        graph.paint_parallel(delta);
    } else {
        vector<int> ids(graph.edges.size());
        iota(ids.begin(), ids.end(), 0);
        graph.paint(ids.data(), delta, 0);
    }
    graph.color.resize(edges.size());
    return {delta, std::move(graph.color)};
}

#endif

/**
 * @brief 二部グラフの最小辺彩色
 */
