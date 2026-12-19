#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_BIPARTITE_EDGE_COLORING_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_BIPARTITE_EDGE_COLORING_CPP

namespace bipartite_edge_coloring_detail {

struct RegularGraph {
    int n;
    vector<pair<int, int>> edges;
    vector<int> color;

    template<class Include>
    vector<char> euler_split(const vector<int> &ids, Include include) const {
        vector<int> head(2 * n, -1);
        vector<pair<int, int>> next(ids.size());
        for (int i = 0; i < int(ids.size()); ++i) {
            if (!include(i)) continue;
            auto [u, v] = edges[ids[i]];
            next[i] = {head[u], head[n + v]};
            head[u] = head[n + v] = i;
        }
        vector<char> side(ids.size(), 2);
        for (int start = 0; start < n; ++start) {
            int v = start;
            while (head[v] != -1) {
                int i = head[v];
                bool from_right = v >= n;
                head[v] = from_right ? next[i].second : next[i].first;
                if (side[i] != 2) continue;
                side[i] = from_right;
                auto [left, right] = edges[ids[i]];
                v = from_right ? left : n + right;
            }
        }
        return side;
    }

    vector<int> remove_matching(vector<int> ids, int degree, int match_color) {
        int m = ids.size();
        long long power = 1;
        while (power < m) power *= 2;
        vector<long long> weight(m, power / degree);
        for (int v = 0; v < n; ++v) ids.push_back(int(color.size()) + v);
        weight.resize(ids.size(), power % degree);
        while (power > 1) {
            auto side = euler_split(ids, [&](int i) { return weight[i] % 2; });
            int extra[2] = {};
            for (int i = m; i < int(ids.size()); ++i) {
                if (side[i] != 2) ++extra[int(side[i])];
            }
            int keep = extra[0] <= extra[1] ? 0 : 1;
            for (int i = 0; i < int(ids.size()); ++i) {
                weight[i] = weight[i] / 2 + (side[i] == keep);
            }
            power /= 2;
        }
        vector<int> rest;
        for (int i = 0; i < m; ++i) {
            if (weight[i]) color[ids[i]] = match_color;
            else rest.push_back(ids[i]);
        }
        return rest;
    }

    void paint(const vector<int> &ids, int degree, int first) {
        if (degree == 1) {
            for (int id : ids) color[id] = first;
            return;
        }
        if (degree % 2) {
            auto rest = remove_matching(ids, degree, first + degree - 1);
            paint(rest, degree - 1, first);
            return;
        }
        auto side = euler_split(ids, [](int) { return true; });
        vector<int> half[2];
        for (int i = 0; i < int(ids.size()); ++i) half[int(side[i])].push_back(ids[i]);
        paint(half[0], degree / 2, first);
        int power = 1;
        while (power < degree / 2) power *= 2;
        int middle = first + degree - power;
        if (power > degree / 2) {
            for (int id : half[0]) {
                if (color[id] >= middle) half[1].push_back(id);
            }
        }
        paint(half[1], power, middle);
    }
};

}

pair<int, vector<int>> bipartite_edge_coloring(int l, int r, const vector<pair<int, int>> &edges) {
    if (edges.empty()) return {0, {}};
    vector<int> left(l), right(r);
    int delta = 0;
    for (auto [u, v] : edges) {
        delta = max(delta, ++left[u]);
        delta = max(delta, ++right[v]);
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
    bipartite_edge_coloring_detail::RegularGraph graph{n, {}, {}};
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
    vector<int> ids(graph.edges.size());
    iota(ids.begin(), ids.end(), 0);
    for (int v = 0; v < n; ++v) graph.edges.emplace_back(v, v);
    graph.paint(ids, delta, 0);
    graph.color.resize(edges.size());
    return {delta, move(graph.color)};
}

#endif

/**
 * @brief 二部グラフの最小辺彩色
 */
