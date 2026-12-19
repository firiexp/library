#ifndef FIRIEXP_LIBRARY_TREE_STRUCTURE_DIAMETER_FROM_EDGES_CPP
#define FIRIEXP_LIBRARY_TREE_STRUCTURE_DIAMETER_FROM_EDGES_CPP

template<class T>
pair<T, vector<int>> tree_diameter_from_edges(int n, const vector<tuple<int, int, T>>& edges) {
    assert(n >= 0 && (int)edges.size() == max(0, n - 1));
    if (!n) return {T{}, {}};

    struct Node {
        int degree = 0, edge_xor = 0;
        int endpoint, parent = -1;
        T longest{};
    };
    vector<Node> node(n);
    for (int v = 0; v < n; ++v) node[v].endpoint = v;
    for (int e = 0; e < n - 1; ++e) {
        const auto& [u, v, w] = edges[e];
        assert(0 <= u && u < n && 0 <= v && v < n && u != v && !(w < T{}));
        for (int x : {u, v}) {
            ++node[x].degree;
            node[x].edge_xor ^= e;
        }
    }

    T best{};
    int left = 0, right = 0, join = 0;
    for (int i = 0; i < n; ++i) {
        int v = i;
        while (node[v].degree == 1) {
            int e = node[v].edge_xor;
            const auto& [a, b, w] = edges[e];
            int u = a ^ b ^ v;
            node[v].parent = u;
            node[v].degree = 0;
            --node[u].degree;
            node[u].edge_xor ^= e;

            T length = node[v].longest + w;
            T through = length + node[u].longest;
            if (best < through) {
                best = through;
                left = node[v].endpoint;
                right = node[u].endpoint;
                join = u;
            }
            if (node[u].longest < length) {
                node[u].longest = length;
                node[u].endpoint = node[v].endpoint;
            }
            v = u;
        }
    }

    vector<int> path;
    for (int v = left; v != join; v = node[v].parent) path.push_back(v);
    path.push_back(join);
    int split = path.size();
    for (int v = right; v != join; v = node[v].parent) path.push_back(v);
    reverse(path.begin() + split, path.end());
    return {best, std::move(path)};
}

#endif

/**
 * @brief 木の直径 (辺集合から求める)
 */
