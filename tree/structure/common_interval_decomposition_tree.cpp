#ifndef FIRIEXP_LIBRARY_TREE_STRUCTURE_COMMON_INTERVAL_DECOMPOSITION_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_STRUCTURE_COMMON_INTERVAL_DECOMPOSITION_TREE_CPP

#include "../../datastructure/segmenttree/lazysegtree.cpp"

struct CommonIntervalDecompositionTree {
    enum class Type { Leaf, JoinAsc, JoinDesc, Cut };
    static constexpr Type Leaf = Type::Leaf;
    static constexpr Type JoinAsc = Type::JoinAsc;
    static constexpr Type JoinDesc = Type::JoinDesc;
    static constexpr Type Cut = Type::Cut;

    struct Node {
        int l, r, mn, mx, parent;
        Type type;
        vector<int> children;
    };

    vector<Node> nodes;
    int root = -1;

    explicit CommonIntervalDecompositionTree(const vector<int> &p) {
        int n = p.size();
        if (n == 0) return;
        nodes.reserve(2 * n - 1);
        LazySegmentTree<RangeMinAdd> width_plus_left(n);
        for (int i = 0; i < n; ++i) width_plus_left.set_raw(i, i);
        width_plus_left.build();
        vector<int> minima, maxima, roots;
        for (int i = 0; i < n; ++i) {
            auto update_extrema = [&](vector<int> &stack, auto better) {
                while (!stack.empty() && better(p[i], p[stack.back()])) {
                    int j = stack.back();
                    stack.pop_back();
                    int l = stack.empty() ? 0 : stack.back() + 1;
                    width_plus_left.apply(l, j + 1, abs(p[i] - p[j]));
                }
                stack.push_back(i);
            };
            update_extrema(minima, less<int>());
            update_extrema(maxima, greater<int>());

            roots.push_back(nodes.size());
            nodes.push_back({i, i + 1, p[i], p[i] + 1, -1, Type::Leaf, {}});
            while (roots.size() >= 2) {
                int first = (int)roots.size() - 2;
                int left = roots[first], right = roots.back();
                auto &a = nodes[left];
                const auto &b = nodes[right];
                Type type = Type::Cut;
                if (a.mx == b.mn) type = Type::JoinAsc;
                if (a.mn == b.mx) type = Type::JoinDesc;
                if (type == Type::Cut) {
                    int l = width_plus_left.search_left(b.l, [i](int x) { return x > i; }) - 1;
                    if (l < 0) break;
                    while (nodes[roots[first]].l > l) --first;
                } else if (a.type == type) {
                    a.r = b.r;
                    a.mn = min(a.mn, b.mn);
                    a.mx = max(a.mx, b.mx);
                    a.children.push_back(right);
                    nodes[right].parent = left;
                    roots.pop_back();
                    continue;
                }
                int parent = nodes.size();
                Node node{nodes[roots[first]].l, b.r, b.mn, b.mx, -1, type,
                          {roots.begin() + first, roots.end()}};
                for (int child : node.children) {
                    nodes[child].parent = parent;
                    node.mn = min(node.mn, nodes[child].mn);
                    node.mx = max(node.mx, nodes[child].mx);
                }
                nodes.push_back(move(node));
                roots.resize(first);
                roots.push_back(parent);
            }
        }
        root = roots.back();
    }

private:
    struct RangeMinAdd {
        using T = int;
        using L = int;
        static T f(T x, T y) { return min(x, y); }
        static T g(T x, L add) { return x + add; }
        static L h(L a, L b) { return a + b; }
        static T e() { return numeric_limits<int>::max(); }
        static L l() { return 0; }
    };
};

#endif

/**
 * @brief 順列の共通区間分解木
 */
