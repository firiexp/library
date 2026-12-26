#ifndef FIRIEXP_LIBRARY_TREE_SUBTREE_STATIC_TOP_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_SUBTREE_STATIC_TOP_TREE_CPP

#include "../path/hld.cpp"

template<class TreeDP>
class StaticTopTree {
    using Value = typename TreeDP::Value;
    using Path = typename TreeDP::Path;
    using Point = typename TreeDP::Point;
    using Summary = variant<Path, Point>;

    enum Kind { Vertex, AddVertex, AddEdge, Rake, Compress };
    struct Node {
        Kind kind;
        int a, b, parent;
        Summary summary;
    };

    vector<Value> values;
    vector<int> vertex_node;
    vector<Node> nodes;

    const Point &point(int i) const { return get<1>(nodes[i].summary); }

    Summary evaluate(Kind kind, int a, int b) const {
        switch (kind) {
        case Vertex:    return Summary(in_place_index<0>, TreeDP::vertex(values[a]));
        case AddVertex: return Summary(in_place_index<0>, TreeDP::add_vertex(point(b), values[a]));
        case AddEdge:   return Summary(in_place_index<1>, TreeDP::add_edge(path(a)));
        case Rake:      return Summary(in_place_index<1>, TreeDP::rake(point(a), point(b)));
        case Compress:  return Summary(in_place_index<0>, TreeDP::compress(path(a), path(b)));
        }
        __builtin_unreachable();
    }

    int make_node(Kind kind, int a, int b = -1) {
        assert(nodes.size() < size_t(numeric_limits<int>::max()));
        int id = nodes.size();
        nodes.push_back({kind, a, b, -1, evaluate(kind, a, b)});
        if (kind == Vertex || kind == AddVertex) vertex_node[a] = id;
        else nodes[a].parent = id;
        if (b != -1) nodes[b].parent = id;
        return id;
    }

    struct WeightedNode {
        int id, weight;
    };

    int merge_weighted(Kind kind, const vector<WeightedNode> &items) {
        int current = items[0].id;
        unsigned long long midpoint = items[0].weight, end = 2 * midpoint;
        vector<pair<int, int>> pending;
        for (int i = 1; i < (int)items.size(); ++i) {
            auto [id, weight] = items[i];
            unsigned long long next = end + weight;
            int common_prefix = __builtin_clzll(midpoint ^ next);
            while (!pending.empty() && pending.back().first > common_prefix) {
                current = make_node(kind, pending.back().second, current);
                pending.pop_back();
            }
            pending.emplace_back(common_prefix, current);
            current = id;
            midpoint = next;
            end = midpoint + weight;
        }
        while (!pending.empty()) {
            current = make_node(kind, pending.back().second, current);
            pending.pop_back();
        }
        return current;
    }

protected:
    const Path &path(int i) const { return get<0>(nodes[i].summary); }
    int vertex_path(int v) const { return vertex_node[v]; }
    int path_parent(int i) const {
        int p = nodes[i].parent;
        return p >= 0 && nodes[p].kind == Compress ? p : -1;
    }
    pair<int, int> path_children(int i) const {
        assert(nodes[i].kind == Compress);
        return {nodes[i].a, nodes[i].b};
    }

    template<class Equal>
    void set_until_equal(int v, Value x, Equal equal) {
        values[v] = std::move(x);
        for (int i = vertex_node[v]; i != -1; i = nodes[i].parent) {
            Node &node = nodes[i];
            auto next = evaluate(node.kind, node.a, node.b);
            if (equal(node.summary, next)) break;
            node.summary = std::move(next);
        }
    }

public:
    StaticTopTree(const HeavyLightDecomposition &hld, vector<Value> initial)
        : values(std::move(initial)), vertex_node(hld.n) {
        assert(hld.n > 0 && (int)values.size() == hld.n);
        nodes.reserve(3 * values.size());
        vector<int> subtree(hld.n);
        vector<WeightedNode> chain, branches;
        for (int end = hld.n; end > 0; ) {
            int first = hld.chain[end - 1].first;
            chain.clear();
            for (int i = first; i < end; ++i) {
                int v = hld.id_inv[i], weight = 1;
                branches.clear();
                for (int u : hld.G[v]) {
                    if (hld.par[u] != v || hld.id[u] == i + 1) continue;
                    branches.push_back({make_node(AddEdge, subtree[u]), hld.sub_size[u]});
                    weight += hld.sub_size[u];
                }
                int id = branches.empty() ? make_node(Vertex, v)
                                          : make_node(AddVertex, v, merge_weighted(Rake, branches));
                chain.push_back({id, weight});
            }
            subtree[hld.id_inv[first]] = merge_weighted(Compress, chain);
            end = first;
        }
    }

    void set(int v, Value x) {
        values[v] = std::move(x);
        for (int i = vertex_node[v]; i != -1; i = nodes[i].parent) {
            Node &node = nodes[i];
            node.summary = evaluate(node.kind, node.a, node.b);
        }
    }

    const Path &all_query() const { return get<0>(nodes.back().summary); }
};

#endif

/**
 * @brief 1点更新付き木DP(Static Top Tree)
 */
