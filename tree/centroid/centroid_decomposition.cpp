#ifndef FIRIEXP_LIBRARY_TREE_CENTROID_CENTROID_DECOMPOSITION_CPP
#define FIRIEXP_LIBRARY_TREE_CENTROID_CENTROID_DECOMPOSITION_CPP

namespace centroid_decomposition_detail {
template<class Index>
struct Rows {
    struct Row {
        vector<int>::const_iterator first, last;
        auto begin() const { return first; }
        auto end() const { return last; }
        size_t size() const { return last - first; }
        bool empty() const { return first == last; }
        int operator[](size_t i) const { return first[i]; }
        int front() const { return *first; }
        int back() const { return last[-1]; }
    };

    vector<Index> offset;
    vector<int> values;

    explicit Rows(size_t n = 0) : offset(n + 1) {}

    Rows(size_t n, const vector<pair<int, int>> &edges, bool both = true) : Rows(n) {
        assert(edges.size() <= size_t(numeric_limits<Index>::max()) / (1 + both));
        for (auto [u, v] : edges) {
            assert(0 <= u && size_t(u) < n && 0 <= v && size_t(v) < n && u != v);
            ++offset[u];
            if (both) ++offset[v];
        }
        partial_sum(offset.begin(), offset.end(), offset.begin());
        values.resize(offset.back());
        for (auto it = edges.rbegin(); it != edges.rend(); ++it) {
            auto [u, v] = *it;
            values[--offset[u]] = v;
            if (both) values[--offset[v]] = u;
        }
    }

    size_t size() const { return offset.size() - 1; }
    bool empty() const { return !size(); }
    bool operator==(const Rows &r) const { return values == r.values && offset == r.offset; }

    Row operator[](size_t v) const {
        assert(v < size());
        return {values.begin() + offset[v], values.begin() + offset[v + 1]};
    }
};

using Graph = Rows<int>;

struct Decomposition {
    struct Node {
        int vertex, up, size;
    };
    vector<Node> order{};

    template<class Graph, class F>
    int build(const Graph &graph, int start, F visit, vector<pair<int, int>> *edges = nullptr) {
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
                if (u == p) continue;
                assert(0 <= u && size_t(u) < graph.size() && top > total + 1);
                order[--top] = {u, total, 1};
            }
            ++total;
        }
        for (int i = total - 1; i > 0; --i)
            order[order[i].up].size += order[i].size;
        return decompose(0, total, -1, 0, visit);
    }

private:
    template<class F>
    int decompose(int l, int r, int p, int dep, F &visit) {
        int half = (r - l) / 2;
        int i = l + half;
        while (order[i].size <= half) i = order[i].up;
        auto [c, up, size] = order[i];
        visit(order, l, r, i, p, dep);
        if (r - l == 1) return c;
        for (int j = i + 1; j < i + size; ) {
            int next = j + order[j].size;
            decompose(j, next, c, dep + 1, visit);
            j = next;
        }
        if (i != l) {
            for (int j = up; j >= l; j = order[j].up) order[j].size -= size;
            for (int j = i + size; j < r; ++j) {
                auto node = order[j];
                if (node.up >= i) node.up -= size;
                order[j - size] = node;
            }
            decompose(l, r - size, c, dep + 1, visit);
        }
        return c;
    }
};

template<class Graph>
inline int build_tree(const Graph &g, int start, Rows<int> &tree, vector<int> &parent,
                      vector<int> *depth = nullptr, vector<pair<int, int>> *edges = nullptr) {
    fill(parent.begin(), parent.end(), -1);
    vector<pair<int, int>> arcs;
    if (!g.empty()) arcs.reserve(g.size() - 1);
    auto visit = [&](const auto &order, int, int, int i, int p, int d) {
        int c = order[i].vertex;
        parent[c] = p;
        if (p != -1) arcs.emplace_back(p, c);
        if (depth) (*depth)[c] = d;
    };
    int root = Decomposition{}.build(g, start, visit, edges);
    tree = {g.size(), arcs, false};
    return root;
}
}

struct CentroidDecomposition {
    int n, root = -1;
    centroid_decomposition_detail::Graph G, children;
    vector<int> parent;

    explicit CentroidDecomposition(int n) : n(n), parent(n, -1) {
        assert(n >= 0);
        if (n) edges.reserve(n - 1);
    }

    void add_edge(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        assert(u != v && max(edges.size(), G.values.size() / 2) < size_t(n - 1));
        edges.emplace_back(u, v);
    }

    int build(int start = 0) {
        assert(n == 0 || (0 <= start && start < n));
        if (G.empty() || G.values.size() < 2 * edges.size()) {
            G = {size_t(n), edges};
            if (int(edges.size()) == n - 1) vector<pair<int, int>>().swap(edges);
        }
        return root = centroid_decomposition_detail::build_tree(G, start, children, parent);
    }

private:
    vector<pair<int, int>> edges;
};

#endif

/**
 * @brief 重心分解(Centroid Decomposition)
 */
