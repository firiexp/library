#ifndef FIRIEXP_LIBRARY_GRAPH_DIRECTED_DOMINATORTREE_CPP
#define FIRIEXP_LIBRARY_GRAPH_DIRECTED_DOMINATORTREE_CPP

#include "../internal/csr.cpp"

class DominatorTree {
    using CSR = graph_detail::CSR<graph_detail::CSRKind::directed>;

    int n;
    bool built = false;
    vector<pair<int, int>> edges;
    vector<int> tin, tout;
    vector<unsigned long long> bridge;
    static constexpr int multiple_entries = -2;

    int eval(int x, vector<int>& path) {
        int root = x, size = 0;
        while (uf_par[root] != root) {
            path[size++] = root;
            root = uf_par[root];
        }
        while (size) {
            int v = path[--size];
            int best = m[uf_par[v]];
            if (semi[best] < semi[m[v]]) m[v] = best;
            uf_par[v] = root;
        }
        return m[x];
    }

    int traverse(int root, const CSR& graph, bool& needs_semi) {
        auto& cursor = tin;
        fill(tout.begin(), tout.end(), -1);
        copy_n(graph.start.begin(), n, cursor.begin());
        int size = 1;
        par[root] = root;
        semi[root] = 0;
        ord[0] = root;
        int v = root;
        while (true) {
            if (cursor[v] == graph.start[v + 1]) {
                tout[v] = size;
                if (v == root) break;
                v = par[v];
                continue;
            }
            int to = graph.elist[cursor[v]++];
            if (semi[to] != -1) {
                if (!needs_semi && tout[to] != -1 && par[to] != v) needs_semi = true;
                continue;
            }
            par[to] = v;
            semi[to] = size;
            ord[size++] = to;
            v = to;
        }
        return size;
    }

    void add_child(int v) {
        bucket_next[v] = bucket_head[idom[v]];
        bucket_head[idom[v]] = v;
    }

    void build_general(int root, int cur) {
        CSR reverse_graph(n, edges, true);
        for (int i = cur - 1; i >= 1; --i) {
            int a = ord[i];
            int best = semi[par[a]];
            for (int ei = reverse_graph.start[a]; ei < reverse_graph.start[a + 1] && best; ++ei) {
                int b = reverse_graph.elist[ei];
                if (semi[b] != -1) {
                    int c = eval(b, tout);
                    best = min(best, semi[c]);
                }
            }
            semi[a] = best;
            bucket_next[a] = bucket_head[ord[semi[a]]];
            bucket_head[ord[semi[a]]] = a;
            int p = par[a];
            for (int b = bucket_head[p]; b != -1; b = bucket_next[b]) {
                U[b] = eval(b, tout);
            }
            bucket_head[p] = -1;
            uf_par[a] = p;
        }
        fill(bucket_head.begin(), bucket_head.end(), -1);
        for (int i = 1; i < cur; ++i) {
            int a = ord[i], b = U[a];
            idom[a] = semi[a] == semi[b] ? ord[semi[a]] : idom[b];
            add_child(a);
        }
        fill(tin.begin(), tin.end(), -1);
        fill(tout.begin(), tout.end(), 1);
        for (int i = cur - 1; i > 0; --i) {
            int v = ord[i];
            tout[idom[v]] += tout[v];
        }
        auto& cursor = reverse_graph.start;
        tin[root] = 0;
        cursor[root] = 1;
        for (int i = 1; i < cur; ++i) {
            int v = ord[i], parent = idom[v];
            tin[v] = cursor[parent];
            cursor[v] = tin[v] + 1;
            cursor[parent] += tout[v];
            tout[v] += tin[v];
        }
    }

public:
    DominatorTree(int n)
        : n(n), tin(n, -1), tout(n, -1), semi(n), ord(n), par(n), uf_par(n), m(n), U(n),
          idom(n), bucket_head(n), bucket_next(n) {
        assert(n >= 0);
    }

    vector<int> semi, ord, par, uf_par, m, U, idom;
    vector<int> bucket_head, bucket_next;

    void add_edge(int a, int b) {
        assert(0 <= a && a < n && 0 <= b && b < n);
        assert(edges.size() < size_t(numeric_limits<int>::max()));
        edges.emplace_back(a, b);
        built = false;
    }

    bool reachable(int v) const {
        assert(built && 0 <= v && v < n);
        return tin[v] != -1;
    }

    bool dominates(int u, int v) const {
        return reachable(u) && reachable(v) && tin[u] <= tin[v] && tin[v] < tout[u];
    }

    bool reachable_without_vertex(int target, int removed) const {
        return reachable(target) && !dominates(removed, target);
    }

    bool reachable_without_edge(int target, int edge_id) const {
        assert(0 <= edge_id && edge_id < (int)edges.size());
        if (!reachable(target)) return false;
        if (!(bridge[edge_id >> 6] >> (edge_id & 63) & 1)) return true;
        int v = edges[edge_id].second;
        return tin[target] < tin[v] || tin[target] >= tout[v];
    }

    void build(int root) {
        built = true;
        if (n == 0) return;
        assert(0 <= root && root < n);
        iota(uf_par.begin(), uf_par.end(), 0);
        iota(m.begin(), m.end(), 0);
        fill(semi.begin(), semi.end(), -1);
        fill(idom.begin(), idom.end(), -1);
        fill(par.begin(), par.end(), -1);
        fill(bucket_head.begin(), bucket_head.end(), -1);
        fill(bucket_next.begin(), bucket_next.end(), -1);
        bool needs_semi = false;
        int cur = traverse(root, CSR(n, edges), needs_semi);
        U[root] = root;
        if (needs_semi) {
            build_general(root, cur);
        } else {
            tin = semi;
            for (int i = 1; i < cur; ++i) {
                int v = ord[i];
                idom[v] = uf_par[v] = par[v];
                semi[v] = tin[par[v]];
                U[v] = v;
                add_child(v);
            }
        }
        bridge.assign((edges.size() + 63) / 64, 0);
        if (cur == 1) return;
        vector<int> unique_entry(n, -1);
        for (int i = 0; i < (int)edges.size(); ++i) {
            auto [u, v] = edges[i];
            if (unique_entry[v] == multiple_entries || !reachable(u) || dominates(v, u)) continue;
            unique_entry[v] = unique_entry[v] == -1 ? i : multiple_entries;
        }
        for (int id : unique_entry) if (id >= 0) bridge[id >> 6] |= 1ULL << (id & 63);
    }
};

/**
 * @brief Dominator Tree
 */

#endif
