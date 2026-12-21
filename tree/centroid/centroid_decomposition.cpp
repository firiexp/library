#ifndef FIRIEXP_LIBRARY_TREE_CENTROID_CENTROID_DECOMPOSITION_CPP
#define FIRIEXP_LIBRARY_TREE_CENTROID_CENTROID_DECOMPOSITION_CPP

namespace centroid_decomposition_detail {
struct Builder {
    const vector<vector<int>> &graph;
    vector<vector<int>> &tree;
    vector<int> &parent;
    vector<int> *depth = nullptr;
    struct Node {
        int vertex, up, size;
    };
    vector<Node> order{};

    int build(int start, vector<pair<int, int>> *edges = nullptr) {
        for (auto &row : tree) row.clear();
        fill(parent.begin(), parent.end(), -1);
        if (graph.empty()) return -1;
        order.resize(graph.size());
        int top = graph.size(), total = 0;
        order[--top] = {start, -1, 1};
        if (edges) edges->reserve(graph.size() - 1);
        while (top < (int)order.size()) {
            auto node = order[top++];
            int v = node.vertex;
            int p = node.up == -1 ? -1 : order[node.up].vertex;
            if (edges && p != -1) edges->emplace_back(p, v);
            order[total] = node;
            for (int u : graph[v]) {
                if (u != p) order[--top] = {u, total, 1};
            }
            ++total;
        }
        for (int i = total - 1; i > 0; --i)
            order[order[i].up].size += order[i].size;
        return decompose(0, total, -1, 0);
    }

private:
    int decompose(int l, int r, int p, int dep) {
        int half = (r - l) / 2;
        int i = l + half;
        while (order[i].size <= half) i = order[i].up;
        auto [c, up, size] = order[i];
        parent[c] = p;
        if (depth) (*depth)[c] = dep;
        if (r - l == 1) return c;
        tree[c].reserve(graph[c].size());
        for (int j = i + 1; j < i + size; ) {
            int next = j + order[j].size;
            tree[c].push_back(decompose(j, next, c, dep + 1));
            j = next;
        }
        if (i != l) {
            for (int j = up; j >= l; j = order[j].up) order[j].size -= size;
            for (int j = i + size; j < r; ++j) {
                auto node = order[j];
                if (node.up >= i) node.up -= size;
                order[j - size] = node;
            }
            tree[c].push_back(decompose(l, r - size, c, dep + 1));
        }
        return c;
    }
};
}

struct CentroidDecomposition {
    int n, root = -1;
    vector<vector<int>> G, children;
    vector<int> parent;

    explicit CentroidDecomposition(int n) : n(n), G(n), children(n), parent(n, -1) {}

    void add_edge(int u, int v) {
        G[u].push_back(v);
        G[v].push_back(u);
    }

    int build(int start = 0) {
        centroid_decomposition_detail::Builder builder{G, children, parent};
        return root = builder.build(start);
    }
};

#endif

/**
 * @brief 重心分解(Centroid Decomposition)
 */
