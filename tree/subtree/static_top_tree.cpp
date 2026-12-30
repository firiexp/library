#ifndef FIRIEXP_LIBRARY_TREE_SUBTREE_STATIC_TOP_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_SUBTREE_STATIC_TOP_TREE_CPP

#include "../path/hld.cpp"

template<class TreeDP>
class StaticTopTree {
    using Value = typename TreeDP::Value;
    using Path = typename TreeDP::Path;
    using Point = typename TreeDP::Point;
    static constexpr int no_node = numeric_limits<int>::max();
    struct Vertex { int node, bottom; };
    struct PathNode { int first, parent; Path summary; };
    struct PointNode { int a, b, parent; Point summary; };

    vector<Value> values;
    vector<Vertex> vertex_node;
    vector<PathNode> paths;
    vector<PointNode> points;

    template<class F>
    auto with_point(int i, F f) const {
        if (i >= 0) return f(TreeDP::add_edge(path(i)));
        return f(points[~i].summary);
    }

    int &parent(int i) { return i >= 0 ? paths[i].parent : points[~i].parent; }

    Path aggregate(int a) const {
        if (a >= 0) return TreeDP::compress(path(a), path(a + 1));
        int b = vertex_node[~a].bottom;
        if (b == no_node) return TreeDP::vertex(values[~a]);
        return with_point(b, [&](const Point &x) { return TreeDP::add_vertex(x, values[~a]); });
    }

    Point branch(int a, int b) const {
        return with_point(a, [&](const Point &x) {
            return with_point(b, [&](const Point &y) { return TreeDP::rake(x, y); });
        });
    }

    int emit(int a) {
        assert(paths.size() < size_t(no_node));
        int id = paths.size();
        paths.push_back({a, no_node, aggregate(a)});
        if (a >= 0) paths[a].parent = paths[a + 1].parent = id;
        else {
            auto &item = vertex_node[~a];
            item.node = id;
            if (item.bottom != no_node) parent(item.bottom) = id;
        }
        return id;
    }

    int make_path(int a, int b) {
        int id = emit(a);
        emit(b);
        return id;
    }

    int make_point(int a, int b) {
        assert(points.size() < size_t(no_node));
        int id = ~int(points.size());
        points.push_back({a, b, no_node, branch(a, b)});
        parent(a) = id;
        parent(b) = id;
        return id;
    }

    template<bool Compress>
    struct Group {
        struct Entry { int id, bit; };
        Entry pending[numeric_limits<unsigned>::digits];
        int h = 0, current = no_node;
        unsigned midpoint = 0, end = 0;
        StaticTopTree &tree;
        explicit Group(StaticTopTree &tree) : tree(tree) {}

        void close() {
            int a = pending[--h].id;
            current = Compress ? tree.make_path(a, current) : tree.make_point(a, current);
        }

        void push(int id, int weight) {
            unsigned next = end + weight;
            if (end) {
                unsigned x = midpoint ^ next;
#if defined(__GNUC__) || defined(__clang__)
                int bit = __builtin_clz(x);
#else
                int bit = numeric_limits<unsigned>::digits;
                do --bit; while (x >>= 1);
#endif
                while (h && pending[h - 1].bit > bit) close();
                assert(h < numeric_limits<unsigned>::digits && (!h || pending[h - 1].bit < bit));
                pending[h++] = {current, bit};
            }
            current = id;
            midpoint = next;
            end = next + weight;
        }

        int finish() {
            while (h) close();
            return current;
        }
    };

protected:
    const Path &path(int i) const { return paths[i].summary; }
    int vertex_path(int v) const { return vertex_node[v].node; }
    int path_parent(int i) const {
        int p = paths[i].parent;
        return p >= 0 && p < no_node && paths[p].first >= 0 ? p : -1;
    }
    pair<int, int> path_children(int i) const {
        assert(paths[i].first >= 0);
        return {paths[i].first, paths[i].first + 1};
    }

    template<class Equal>
    void set_until_equal(int v, Value x, Equal equal) {
        assert(0 <= v && v < int(values.size()));
        values[v] = std::move(x);
        int i = vertex_path(v);
        for (;;) {
            while (i >= 0) {
                if (i == no_node) return;
                auto &u = paths[i];
#if defined(__GNUC__) || defined(__clang__)
                if (0 <= u.parent && u.parent < no_node) __builtin_prefetch(&paths[u.parent]);
#endif
                auto y = aggregate(u.first);
                if (equal(u.summary, y)) return;
                u.summary = std::move(y);
                i = u.parent;
            }
            while (i < 0) {
                auto &u = points[~i];
                auto y = branch(u.a, u.b);
                if (equal(u.summary, y)) return;
                u.summary = std::move(y);
                i = u.parent;
            }
        }
    }

public:
    StaticTopTree(const HeavyLightDecomposition &hld, vector<Value> initial)
        : values(std::move(initial)), vertex_node(hld.n) {
        assert(hld.n > 0 && values.size() == size_t(hld.n));
        assert(hld.sub_size[hld.id_inv[0]] == hld.n);
        int chains = 0;
        for (int i = 0; i < hld.n; ++i) chains += hld.chain[i].first == i;
        assert(2 * values.size() - chains <= size_t(no_node));
        paths.reserve(2 * values.size() - chains);
        points.reserve(chains - 1);
        vector<int> subtree(hld.n);
        for (int end = hld.n; end > 0; ) {
            int first = hld.chain[end - 1].first;
            Group<true> chain(*this);
            for (int i = first; i < end; ++i) {
                int v = hld.id_inv[i], weight = 1;
                Group<false> branches(*this);
                int j = i + 1;
                if (j < end) j += hld.sub_size[hld.id_inv[j]];
                for (int last = i + hld.sub_size[v]; j < last; ) {
                    int u = hld.id_inv[j];
                    branches.push(subtree[j], hld.sub_size[u]);
                    weight += hld.sub_size[u];
                    j += hld.sub_size[u];
                }
                vertex_node[v].bottom = branches.finish();
                chain.push(~v, weight);
            }
            subtree[first] = emit(chain.finish());
            end = first;
        }
    }

    void set(int v, Value x) {
        set_until_equal(v, std::move(x), [](const auto &, const auto &) { return false; });
    }

    const Path &all_query() const { return paths.back().summary; }
};

#endif

/**
 * @brief 1点更新付き木DP(Static Top Tree)
 */
