#ifndef FIRIEXP_LIBRARY_TREE_STRUCTURE_DIAMETER_CPP
#define FIRIEXP_LIBRARY_TREE_STRUCTURE_DIAMETER_CPP

namespace tree_diameter_detail {
template<class F>
void for_each_neighbor(const vector<int> &edges, F visit) {
    for (auto it = edges.rbegin(); it != edges.rend(); ++it) visit(*it, 1);
}

template<class T, class F>
void for_each_neighbor(const vector<pair<int, T>> &edges, F visit) {
    for (const auto &[to, cost] : edges) visit(to, cost);
}

template<class T, class Edge>
pair<T, pair<int, int>> endpoints(const vector<vector<Edge>> &g, vector<int> *parent) {
    if (g.empty()) return {T(), {-1, -1}};
    struct State {
        int v, prev;
        T dist;
    };
    vector<State> stack;
    auto farthest = [&](int start, vector<int> *parents) {
        pair<T, int> best{T(), start};
        stack.push_back({start, -1, T()});
        while (!stack.empty()) {
            State cur = stack.back();
            stack.pop_back();
            if (parents) (*parents)[cur.v] = cur.prev;
            if (best.first < cur.dist) best = {cur.dist, cur.v};
            for_each_neighbor(g[cur.v], [&](int to, const T &cost) {
                if (to != cur.prev) stack.push_back({to, cur.v, T(cur.dist + cost)});
            });
        }
        return best;
    };
    int s = farthest(0, nullptr).second;
    auto [length, t] = farthest(s, parent);
    return {length, {s, t}};
}

template<class T, class Edge>
pair<T, vector<int>> path(const vector<vector<Edge>> &g) {
    vector<int> parent(g.size());
    auto [length, ends] = endpoints<T>(g, &parent);
    vector<int> vertices;
    for (int v = ends.second; v != -1; v = parent[v]) vertices.push_back(v);
    return {length, std::move(vertices)};
}
}

inline pair<int, pair<int, int>> tree_diameter(const vector<vector<int>> &g) {
    return tree_diameter_detail::endpoints<int>(g, nullptr);
}

template<class T>
pair<T, pair<int, int>> tree_diameter(const vector<vector<pair<int, T>>> &g) {
    return tree_diameter_detail::endpoints<T>(g, nullptr);
}

inline int diameter(const vector<vector<int>> &g) {
    return tree_diameter(g).first;
}

template<class T>
T diameter(const vector<vector<pair<int, T>>> &g) {
    return tree_diameter(g).first;
}

inline pair<int, vector<int>> tree_diameter_path(const vector<vector<int>> &g) {
    return tree_diameter_detail::path<int>(g);
}

template<class T>
pair<T, vector<int>> tree_diameter_path(const vector<vector<pair<int, T>>> &g) {
    return tree_diameter_detail::path<T>(g);
}

#endif

/**
 * @brief 木の直径(Tree Diameter)
 */
