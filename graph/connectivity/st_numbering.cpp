#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_ST_NUMBERING_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_ST_NUMBERING_CPP

inline vector<int> st_numbering(const vector<vector<int>> &g, int s, int t) {
    assert(g.size() <= size_t(numeric_limits<int>::max()));
    int n = g.size();
    if (s < 0 || s >= n || t < 0 || t >= n || s == t) return {};

    if (g[s].empty() || g[t].empty()) return {};
    for (int v = 0; v < n; ++v) {
        assert(g[v].size() <= size_t(numeric_limits<int>::max()));
        if (g[v].size() < 2 && v != s && v != t) return {};
    }

    struct Node {
        int parent, low;
    };
    vector<Node> nodes;
    nodes.reserve(min(n, 256));
    vector<int> index(n, -1), cursor(n, 0), vertices;
    vertices.reserve(min(n, 256));
    auto visit = [&](int v, int parent) {
        if (nodes.size() == nodes.capacity()) nodes.reserve(n);
        int i = nodes.size();
        index[v] = i;
        nodes.push_back({parent, i});
        vertices.push_back(v);
        return i;
    };
    int source = visit(s, -1);
    int sink = visit(t, source);
    for (int i = sink; i != source;) {
        const auto &adj = g[vertices[i]];
        int pos = cursor[i], low = nodes[i].low;
        while (pos < int(adj.size()) && index[adj[pos]] != -1) {
            low = min(low, index[adj[pos++]]);
        }
        nodes[i].low = low;
        if (pos == int(adj.size())) {
            int p = nodes[i].parent;
            if (i != sink && low >= p) return {};
            nodes[p].low = min(nodes[p].low, low);
            i = p;
        } else {
            cursor[i] = pos + 1;
            i = visit(adj[pos], i);
        }
    }
    if (int(nodes.size()) != n || nodes[sink].low != source) return {};

    vector<int> prev = std::move(index), next = std::move(cursor);
    vector<unsigned char> positive(n);
    prev[source] = next[source] = sink;
    prev[sink] = next[sink] = source;
    for (int i = sink + 1; i < n; ++i) {
        int p = nodes[i].parent;
        bool after = positive[nodes[i].low];
        int left = after ? p : prev[p], right = next[left];
        prev[i] = left;
        next[i] = right;
        next[left] = prev[right] = i;
        positive[p] = !after;
    }
    vector<int> order = std::move(prev);
    for (int i = 0, v = source; i < n; ++i, v = next[v]) order[i] = vertices[v];
    return order;
}

#endif

/**
 * @brief 無向グラフの st-numbering
 */
