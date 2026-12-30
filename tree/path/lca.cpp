#ifndef FIRIEXP_LIBRARY_TREE_PATH_LCA_CPP
#define FIRIEXP_LIBRARY_TREE_PATH_LCA_CPP

#include "../../datastructure/static_range/static_range_minimum.cpp"
#include "../../graph/internal/csr.cpp"

class LCA {
    using Graph = graph_detail::CSR<graph_detail::CSRKind::undirected>;
    Graph g;
    vector<pair<int, int>> edges;
    vector<int> preorder;
    StaticRangeMinimum<int> table;
    bool built = false;

    static int checked_size(size_t n) {
        assert(n <= size_t(numeric_limits<int>::max() / 2) + 1);
        return n;
    }

    void traverse(int root, bool prepare) {
        built = true;
        vs.clear();
        if (n == 0) return;
        assert(0 <= root && root < n);
        if (n == 1) {
            vs.push_back(root);
            id[root] = depth[root] = 0;
            return;
        }
        if (g.start.empty()) {
            assert((int)edges.size() == n - 1);
            g = Graph(n, edges);
            vector<pair<int, int>>().swap(edges);
        }
        preorder.clear();
        vector<int> parents;
        int count = 0;
        if (prepare) {
            parents.resize(n - 1);
            preorder.resize(n);
            preorder[root] = 0;
        }
        vs.resize(2 * size_t(n) - 1);
        int last = vs.size(), head = 0, top = last;
        vs[--top] = root;
        int level = 0;
        while (top < last) {
            int v = vs[top++];
            if (v < 0) {
                --level;
                vs[head++] = -1 - v;
                continue;
            }
            int p = head ? vs[head - 1] : -1;
            if (prepare && head) {
                parents[count++] = id[p];
                preorder[v] = count;
            }
            id[v] = head;
            depth[v] = level++;
            vs[head++] = v;
            for (int j = g.start[v + 1]; j > g.start[v];) {
                int u = g.elist[--j];
                assert(0 <= u && u < n);
                if (u == p) continue;
                assert(top - head >= 2);
                vs[--top] = -1 - v;
                vs[--top] = u;
            }
        }
        assert(head == last);
        if (prepare) table.build(std::move(parents));
    }

public:
    int n;
    vector<int> vs, depth, id;

    explicit LCA(int n) : n(checked_size(n)), depth(n), id(n) {
        if (n) edges.reserve(n - 1);
    }

    explicit LCA(const vector<vector<int>>& graph, int root = 0)
        : n(checked_size(graph.size())), depth(n), id(n) {
        g.start.resize(n + 1);
        g.elist.reserve(2 * size_t(n));
        for (int v = 0; v < n; ++v) {
            g.elist.insert(g.elist.end(), graph[v].begin(), graph[v].end());
            g.start[v + 1] = g.elist.size();
        }
        build(root);
    }

    void add_edge(int a, int b) {
        assert(0 <= a && a < n && 0 <= b && b < n && g.start.empty());
        assert((int)edges.size() < n - 1);
        edges.emplace_back(a, b);
        built = false;
    }

    void eulertour(int root = 0) { traverse(root, false); }
    void build(int root = 0) { traverse(root, true); }

    int lca(int u, int v) const {
        assert(built && 0 <= u && u < n && 0 <= v && v < n);
        if (u == v) return u;
        assert(!preorder.empty());
        int a = preorder[u], b = preorder[v];
        int left = min(a, b);
        return vs[table.query(left, left + abs(a - b))];
    }

    int dist(int u, int v) const {
        int w = lca(u, v);
        return (depth[u] - depth[w]) + (depth[v] - depth[w]);
    }
};

/**
 * @brief 最近共通祖先(LCA)
 */

#endif
