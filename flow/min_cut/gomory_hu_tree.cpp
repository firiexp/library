#ifndef FIRIEXP_LIBRARY_FLOW_MIN_CUT_GOMORY_HU_TREE_CPP
#define FIRIEXP_LIBRARY_FLOW_MIN_CUT_GOMORY_HU_TREE_CPP

#include "../max_flow/dinic.cpp"
#include "../../graph/connectivity/biconnected_components.cpp"
#include "../../graph/internal/block_list.cpp"
#include "../../datastructure/static_range/static_range_minimum.cpp"
#include "../../datastructure/unionfind/unionfind.cpp"
#include "../../tree/subtree/subtree_ranges.cpp"

template<class T = long long>
class GomoryHuTree {
    static_assert(numeric_limits<T>::is_integer && numeric_limits<T>::is_signed,
                  "GomoryHuTree requires a signed integer capacity type");

public:
    struct Edge {
        int u, v;
        T capacity;
    };

private:
    vector<Edge> tree_edges;
    vector<int> position, preorder;
    vector<pair<int, int>> interval;
    StaticRangeMinimum<int> minimum;

    using Graph = vector<vector<typename Dinic<T, false>::edge>>;

    static bool singleton_cuts(const Graph &graph, T largest) {
        int n = graph.size();
        if (largest == numeric_limits<T>::max()) return false;
        if (n == 3) return true;
        for (const auto &row : graph) if (int(row.size()) < n / 2) return false;
        T cap = (largest - 1) / (n - 1) + 1;
        T least = largest;
        for (const auto &row : graph) {
            T sum = 0;
            for (const auto &e : row) sum += min<T>(e.cap, cap);
            least = min(least, sum);
        }
        auto enough = [&](int k) {
            T threshold = (largest - 1) / k + 1;
            return least >= threshold && (least - threshold) / (k - 1) >= cap;
        };
        return enough(2) && enough(n / 2);
    }

    void build_block(const vector<int> &vertices, const Graph &original) {
        int n = vertices.size();
        vector<T> degree(n);
        constexpr T limit = numeric_limits<T>::max();
        for (int v = 0; v < n; ++v) {
            for (const auto &e : original[v]) degree[v] += min<T>(limit - degree[v], e.cap);
        }
        int center = max_element(degree.begin(), degree.end()) - degree.begin();
        if (singleton_cuts(original, degree[center])) {
            for (int v = 0; v < n; ++v) if (v != center)
                tree_edges.push_back({vertices[v], vertices[center], degree[v]});
            return;
        }
        vector<int> parent(n);
        vector<T> cut(n);
        Dinic<T, false> flow(n);
        for (int s = 1; s < n; ++s) {
            int t = parent[s];
            flow.G = original;
            T value = flow.flow(s, t, min(degree[s], degree[t]));
            if (value == degree[s] && value < limit) {
                cut[s] = value;
                continue;
            }
            vector<char> side;
            if (value == degree[t] && value < limit) {
                side.assign(n, true);
                side[t] = false;
            } else {
                side = flow.min_cut(s);
            }
            for (int v = 1; v < n; ++v)
                if (v != s && parent[v] == t && side[v]) parent[v] = s;
            if (t != 0 && side[parent[t]]) {
                parent[s] = parent[t];
                parent[t] = s;
                cut[s] = cut[t];
                cut[t] = value;
            } else {
                cut[s] = value;
            }
        }
        for (int v = 1; v < n; ++v)
            tree_edges.push_back({vertices[v], vertices[parent[v]], cut[v]});
    }

    void build_tree(int n, const vector<Edge> &edges) {
        BiconnectedComponents blocks(n);
        for (auto [u, v, capacity] : edges) {
            assert(0 <= u && u < n && 0 <= v && v < n && capacity >= 0);
            if (u == v || !capacity) continue;
            blocks.add_edge(u, v);
        }
        int count = blocks.build(false);
        vector<pair<int, int>>().swap(blocks.edges);
        tree_edges.reserve(n - 1);
        for (int v = 1; v < n; ++v) if (blocks.par[v] == -1) tree_edges.push_back({v, 0, 0});
        vector<int> block(n), local(n);
        for (int c = 0; c < count; ++c) {
            auto vs = blocks.component_vertices(c);
            int root = *min_element(vs.begin(), vs.end(), [&](int u, int v) {
                return blocks.ord[u] < blocks.ord[v];
            });
            for (int v : vs) if (v != root) block[v] = c;
        }
        auto component = [&](const Edge &e) {
            if (e.u == e.v || !e.capacity) return -1;
            return block[blocks.ord[e.u] < blocks.ord[e.v] ? e.v : e.u];
        };
        graph_detail::BlockList<int> ids;
        ids.ends.resize(count);
        for (const Edge &e : edges) {
            int c = component(e);
            if (c != -1) ++ids.ends[c];
        }
        ids.allocate();
        for (int i = 0; i < int(edges.size()); ++i) {
            int c = component(edges[i]);
            if (c != -1) ids.data[ids.ends[c]++] = i;
        }
        for (int c = 0; c < count; ++c) {
            auto vs = blocks.component_vertices(c);
            if (vs.size() == 1) continue;
            if (vs.size() == 2) {
                T sum = 0;
                for (int i : ids[c]) sum += edges[i].capacity;
                tree_edges.push_back({vs[0], vs[1], sum});
                continue;
            }
            if (vs.size() == ids[c].size()) {
                int removed = *min_element(ids[c].begin(), ids[c].end(), [&](int i, int j) {
                    return edges[i].capacity < edges[j].capacity;
                });
                for (int i : ids[c]) if (i != removed) {
                    Edge e = edges[i];
                    e.capacity += edges[removed].capacity;
                    tree_edges.push_back(e);
                }
                continue;
            }
            vector<int> vertices(vs.begin(), vs.end());
            sort(vertices.begin(), vertices.end());
            for (int i = 0; i < int(vertices.size()); ++i) local[vertices[i]] = i;
            Graph graph(vertices.size());
            vector<int> first(vertices.size(), -1), next;
            auto indices = ids[c];
            next.reserve(indices.size());
            for (int i : indices) {
                int u = local[min(edges[i].u, edges[i].v)];
                next.push_back(first[u]);
                first[u] = int(next.size()) - 1;
            }
            for (int u = 0; u < int(vertices.size()); ++u) {
                for (int j = first[u]; j >= 0; j = next[j]) {
                    const auto &e = edges[indices[j]];
                    int v = local[max(e.u, e.v)];
                    auto &row = graph[v];
                    if (!row.empty() && row.back().to == u) {
                        row.back().cap += e.capacity;
                        graph[u][row.back().rev].cap += e.capacity;
                    } else {
                        graph[u].emplace_back(v, e.capacity, row.size());
                        row.emplace_back(u, e.capacity, graph[u].size() - 1);
                    }
                }
            }
            build_block(vertices, graph);
        }
    }

    void index_tree(int n) {
        sort(tree_edges.begin(), tree_edges.end(), [](const Edge &a, const Edge &b) {
            return a.capacity < b.capacity;
        });
        vector<pair<int, int>> edges;
        edges.reserve(n - 1);
        for (const Edge &e : tree_edges) edges.emplace_back(e.u, e.v);
        interval = subtree_ranges(n, edges);
        preorder.resize(n);
        for (int v = 0; v < n; ++v) preorder[interval[v].first] = v;
        for (Edge &e : tree_edges) if (interval[e.u].first < interval[e.v].first) swap(e.u, e.v);

        UnionFind sets(n);
        vector<int> tail(n), next(n), boundary(n);
        iota(tail.begin(), tail.end(), 0);
        for (int i = n - 2; i >= 0; --i) {
            auto [a, b] = sets.unite(tree_edges[i].u, tree_edges[i].v);
            next[tail[a]] = b;
            boundary[tail[a]] = i;
            tail[a] = tail[b];
        }
        vector<int> cuts(n - 1);
        int v = sets.root(0);
        for (int i = 0; i < n - 1; ++i) {
            position[v] = i;
            cuts[i] = boundary[v];
            v = next[v];
        }
        position[v] = n - 1;
        minimum.build(std::move(cuts));
    }

    int separating_edge(int u, int v) const {
        assert(0 <= u && u < int(position.size()) && 0 <= v && v < int(position.size()) && u != v);
        int i = position[u], j = position[v];
        return minimum.query(min(i, j), max(i, j));
    }

public:
    GomoryHuTree(int n, const vector<Edge> &edges) : position(n) {
        assert(n >= 1);
        build_tree(n, edges);
        index_tree(n);
    }

    const vector<Edge> &edges() const { return tree_edges; }

    T min_cut(int u, int v) const {
        return tree_edges[separating_edge(u, v)].capacity;
    }

    vector<bool> min_cut_side(int u, int v) const {
        int removed = separating_edge(u, v);
        vector<bool> side(position.size());
        auto [l, r] = interval[tree_edges[removed].u];
        for (int i = l; i < r; ++i) side[preorder[i]] = true;
        if (!side[u]) side.flip();
        return side;
    }
};

#endif

/**
 * @brief 全頂点対最小カット(Gomory–Hu木)
 */
