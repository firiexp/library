#ifndef FIRIEXP_LIBRARY_TREE_STRUCTURE_DIAMETER_CPP
#define FIRIEXP_LIBRARY_TREE_STRUCTURE_DIAMETER_CPP

namespace tree_diameter_detail {
inline int target(int e) { return e; }
inline int cost(int) { return 1; }

template<class T>
int target(const pair<int, T> &e) { return e.first; }

template<class T>
const T &cost(const pair<int, T> &e) { return e.second; }

template<class T, class Edge>
pair<T, pair<int, int>> endpoints(const vector<vector<Edge>> &g, vector<int> *parent) {
    if (g.empty()) return {T(), {-1, -1}};
    assert(g.size() <= size_t(numeric_limits<int>::max()));
    if (g.size() == 1) {
        if (parent) (*parent)[0] = -1;
        return {T(), {0, 0}};
    }
    struct State {
        int v, prev;
        T dist;
    };
    vector<State> stack;
    stack.reserve(g.size() / 2);
    auto farthest = [&](int start, vector<int> *parents) {
        pair<T, int> best{T(), start};
        State cur{start, -1, T()};
        for (;;) {
            int v = cur.v;
            if (parents) (*parents)[v] = cur.prev;
            if (cur.prev >= 0 && g[v].size() == 2) {
                const auto &e = g[v][target(g[v][0]) == cur.prev];
                int u = target(e);
                assert(0 <= u && u < int(g.size()) && u != v && !(cost(e) < T()));
                cur = {u, v, T(cur.dist + cost(e))};
                continue;
            }
            if (cur.prev >= 0 && g[v].size() == 1) {
                if (best.first < cur.dist) best = {cur.dist, v};
            } else {
                for (const auto &e : g[v]) {
                    int u = target(e);
                    assert(0 <= u && u < int(g.size()) && u != v && !(cost(e) < T()));
                    if (u == cur.prev) continue;
                    T length = T(cur.dist + cost(e));
                    if (g[u].size() == 1) {
                        if (parents) (*parents)[u] = v;
                        if (best.first < length) best = {length, u};
                    } else stack.push_back({u, v, length});
                }
            }
            if (stack.empty()) break;
            cur = stack.back();
            stack.pop_back();
        }
        return best;
    };
    int s = farthest(0, nullptr).second;
    auto [length, t] = farthest(s, parent);
    return {length, {s, t}};
}

template<class T, class Edge>
pair<T, vector<int>> path(const vector<vector<Edge>> &g) {
    if (g.empty()) return {T(), {}};
    vector<int> parent(g.size());
    auto [length, ends] = endpoints<T>(g, &parent);
    vector<int> vertices;
    int count = 0;
    for (int v = ends.second; v != -1; v = parent[v]) ++count;
    vertices.reserve(count);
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
