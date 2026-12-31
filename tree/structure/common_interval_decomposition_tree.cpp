#ifndef FIRIEXP_LIBRARY_TREE_STRUCTURE_COMMON_INTERVAL_DECOMPOSITION_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_STRUCTURE_COMMON_INTERVAL_DECOMPOSITION_TREE_CPP

#include "../../datastructure/static_range/static_range_minimum.cpp"
#include "../../graph/internal/block_list.cpp"

struct CommonIntervalDecompositionTree {
    enum class Type { Leaf, JoinAsc, JoinDesc, Cut };
    static constexpr Type Leaf = Type::Leaf;
    static constexpr Type JoinAsc = Type::JoinAsc;
    static constexpr Type JoinDesc = Type::JoinDesc;
    static constexpr Type Cut = Type::Cut;

    struct Node {
        int l, r, mn, mx, parent;
        Type type;
        int child_start = 0, degree = 0;
    };

    vector<Node> nodes;
    int root = -1;

    explicit CommonIntervalDecompositionTree(const vector<int> &p) {
        assert(p.size() <= size_t(numeric_limits<int>::max() / 2) + 1);
        int n = p.size();
        if (!n) return;
        assert(0 <= p[0] && p[0] < n);
        nodes.reserve(2 * size_t(n) - 1);
        nodes.push_back({0, 1, p[0], p[0] + 1, -1, Type::Leaf});
        if (n == 1) {
            root = 0;
            return;
        }

        vector<pair<int, int>> bounds;
        vector<int> roots, candidates, pending;
        roots.reserve(2 * size_t(n) - 2);
        candidates.reserve(n);
        pending.reserve(n);
        roots.push_back(0);
        for (int i = 1; i < n; ++i) {
            assert(0 <= p[i] && p[i] < n);
            const auto &last = nodes[roots.back()];
            int l = last.l, r = i;
            if (p[i] != last.mx && p[i] + 1 != last.mn) {
                if (bounds.empty()) bounds = crossings(p);
                tie(l, r) = bounds[i];
            }
            candidates.push_back(int(roots.size()) - 1);
            while (!candidates.empty() && nodes[roots[candidates.back()]].l > l) candidates.pop_back();
            while (!pending.empty() && bounds[pending.back()].second <= r) pending.pop_back();
            if (r > i) pending.push_back(i);

            roots.push_back(nodes.size());
            nodes.push_back({i, i + 1, p[i], p[i] + 1, -1, Type::Leaf});
            while (!candidates.empty()) {
                int first = candidates.back();
                int left = roots[first], right = roots.back();
                auto &a = nodes[left];
                if (!pending.empty() && a.l < pending.back()) break;
                candidates.pop_back();
                const auto &b = nodes[right];
                Type type = Type::Cut;
                if (first + 2 == int(roots.size())) {
                    assert(a.mx == b.mn || a.mn == b.mx);
                    type = a.mx == b.mn ? Type::JoinAsc : Type::JoinDesc;
                }
                if (type != Type::Cut && a.type == type) {
                    a.r = b.r;
                    a.mn = min(a.mn, b.mn);
                    a.mx = max(a.mx, b.mx);
                    ++a.degree;
                    nodes[right].parent = left;
                    roots.pop_back();
                    continue;
                }
                int parent = nodes.size();
                Node node{a.l, b.r, b.mn, b.mx, -1, type};
                for (int k = first; k < int(roots.size()); ++k) {
                    int child = roots[k];
                    nodes[child].parent = parent;
                    node.mn = min(node.mn, nodes[child].mn);
                    node.mx = max(node.mx, nodes[child].mx);
                }
                node.degree = int(roots.size()) - first;
                nodes.push_back(node);
                roots.resize(first);
                roots.push_back(parent);
            }
        }
        assert(roots.size() == 1);
        root = roots.back();
        int total = 0;
        for (auto &node : nodes) {
            total += node.degree;
            node.child_start = total;
        }
        assert(total == int(nodes.size()) - 1);
        child_ids = std::move(roots);
        child_ids.resize(total);
        for (int i = int(nodes.size()); i-- > 0;) {
            int parent = nodes[i].parent;
            if (parent >= 0) child_ids[--nodes[parent].child_start] = i;
        }
    }

    graph_detail::BlockList<int>::Row children(int v) const {
        assert(0 <= v && v < int(nodes.size()));
        int end = nodes[v].child_start + nodes[v].degree;
        return {child_ids.begin() + nodes[v].child_start, child_ids.begin() + end};
    }

private:
    vector<int> child_ids;

    static vector<pair<int, int>> crossings(const vector<int> &p) {
        int n = p.size();
        vector<int> pos(n, -1);
        for (int i = 0; i < n; ++i) {
            assert(0 <= p[i] && p[i] < n && pos[p[i]] == -1);
            pos[p[i]] = i;
        }
        vector<pair<int, int>> bounds(n);
        if (n <= 64) {
            for (int i = 1; i < n; ++i) {
                auto [x, y] = minmax(p[i - 1], p[i]);
                auto [l, r] = minmax_element(pos.begin() + x, pos.begin() + y + 1);
                bounds[i] = {*l, *r};
            }
        } else {
            StaticRangeMinimum<int> rmq(pos);
            for (int i = 1; i < n; ++i) {
                auto [x, y] = minmax(p[i - 1], p[i]);
                bounds[i].first = rmq.query(x, y + 1);
            }
            for (int &x : pos) x = -x;
            rmq.build(std::move(pos));
            for (int i = 1; i < n; ++i) {
                auto [x, y] = minmax(p[i - 1], p[i]);
                bounds[i].second = -rmq.query(x, y + 1);
            }
        }
        return bounds;
    }
};

#endif

/**
 * @brief 順列の共通区間分解木
 */
