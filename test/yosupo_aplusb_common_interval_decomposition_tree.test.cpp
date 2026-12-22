#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../tree/structure/common_interval_decomposition_tree.cpp"

using Tree = CommonIntervalDecompositionTree;
using Type = Tree::Type;
using Interval = pair<int, int>;

static_assert(Tree::Leaf == Type::Leaf && Tree::Cut == Type::Cut);
static_assert(Tree::JoinAsc == Type::JoinAsc && Tree::JoinDesc == Type::JoinDesc);

void check_small(const vector<int> &p) {
    int n = p.size();
    Tree tree(p);
    if (n == 0) {
        assert(tree.root == -1 && tree.nodes.empty());
        return;
    }
    set<Interval> common;
    for (int l = 0; l < n; ++l) {
        for (int r = l + 1; r <= n; ++r) {
            auto [mn, mx] = minmax_element(p.begin() + l, p.begin() + r);
            if (*mx - *mn == r - l - 1) common.emplace(l, r);
        }
    }
    vector<Interval> strong;
    for (auto [l, r] : common) {
        bool crossed = false;
        for (auto [a, b] : common) {
            if ((a < l && l < b && b < r) || (l < a && a < r && r < b)) crossed = true;
        }
        if (!crossed) strong.emplace_back(l, r);
    }

    map<Interval, int> id;
    for (int v = 0; v < (int)tree.nodes.size(); ++v) {
        const auto &node = tree.nodes[v];
        id[{node.l, node.r}] = v;
    }
    assert(id.size() == strong.size() && tree.nodes.size() == strong.size());
    vector<vector<int>> children(strong.size());
    for (auto [l, r] : strong) {
        int v = id.at({l, r}), parent = -1, shortest = n + 1;
        for (auto [a, b] : strong) {
            if (a <= l && r <= b && r - l < b - a && b - a < shortest) {
                parent = id.at({a, b});
                shortest = b - a;
            }
        }
        assert(tree.nodes[v].parent == parent);
        if (parent == -1) assert(tree.root == v);
        else children[parent].push_back(v);
    }
    set<Interval> represented;
    for (auto [l, r] : strong) {
        int v = id.at({l, r});
        const auto &node = tree.nodes[v];
        auto [mn, mx] = minmax_element(p.begin() + l, p.begin() + r);
        assert(node.mn == *mn && node.mx == *mx + 1);
        auto ids = tree.children(v);
        assert(node.degree == int(children[v].size()));
        assert(ids.size() == children[v].size() && equal(ids.begin(), ids.end(), children[v].begin()));
        represented.emplace(l, r);
        if (r == l + 1) {
            assert(node.type == Type::Leaf);
            continue;
        }
        bool linear = true;
        for (int a = 0; a < (int)ids.size(); ++a) {
            for (int b = a; b < (int)ids.size(); ++b) {
                Interval span{tree.nodes[ids[a]].l, tree.nodes[ids[b]].r};
                if (!common.count(span)) linear = false;
                if (node.type == tree.JoinAsc || node.type == tree.JoinDesc) represented.insert(span);
            }
        }
        if (linear) {
            int second = tree.nodes[ids[1]].l;
            assert(node.type == (p[l] < p[second] ? Type::JoinAsc : Type::JoinDesc));
        } else {
            assert(node.type == Type::Cut);
        }
    }
    assert(represented == common);
}

void check_wide(const vector<int> &p, Type type) {
    Tree tree(p);
    int n = p.size();
    const auto &root = tree.nodes[tree.root];
    auto ids = tree.children(tree.root);
    assert((int)tree.nodes.size() == n + 1 && int(ids.size()) == n);
    assert(root.type == type && root.parent == -1);
    assert(root.l == 0 && root.r == n && root.mn == 0 && root.mx == n);
    for (int i = 0; i < n; ++i) {
        const auto &leaf = tree.nodes[ids[i]];
        assert(leaf.l == i && leaf.r == i + 1 && leaf.mn == p[i] && leaf.mx == p[i] + 1);
        assert(leaf.type == Type::Leaf && leaf.parent == tree.root && tree.children(ids[i]).empty());
    }
}

void check_crossings() {
    mt19937 rng(39743);
    for (int n : {9, 31, 63, 64, 65, 66, 127, 128, 129, 255, 256, 257, 513}) {
        vector<int> p(n);
        iota(p.begin(), p.end(), 0);
        for (int i = 0; i < 6; ++i) {
            shuffle(p.begin(), p.end(), rng);
            check_small(p);
        }
        for (int i = 0; i < n; ++i) p[i] = n / 2 + (i % 2 ? -(i + 1) / 2 : i / 2);
        swap(p[n - 3], p[n - 1]);
        check_small(p);
        reverse(p.begin(), p.end());
        check_small(p);
    }
}

void check_copy() {
    Tree tree({0, 1, 3, 2, 5, 4, 6});
    const Tree copy = tree;
    const auto root = copy.children(copy.root);
    tree = Tree({});
    assert(copy.nodes[copy.root].degree == 5 && root.size() == 5);
    vector<Interval> spans;
    for (int v : root) {
        const auto &node = copy.nodes[v];
        assert(node.parent == copy.root);
        spans.emplace_back(node.l, node.r);
        auto ids = copy.children(v);
        if (node.type == Type::Leaf) {
            assert(ids.empty());
        } else {
            assert(node.type == Type::JoinDesc && ids.size() == 2);
            assert(copy.nodes[ids[0]].l == node.l && copy.nodes[ids[1]].r == node.r);
        }
    }
    assert(spans == vector<Interval>({{0, 1}, {1, 2}, {2, 4}, {4, 6}, {6, 7}}));
}

int main() {
    check_copy();
    check_crossings();
    for (int n = 0; n <= 8; ++n) {
        vector<int> p(n);
        iota(p.begin(), p.end(), 0);
        do {
            check_small(p);
        } while (next_permutation(p.begin(), p.end()));
    }
    int n = 100000;
    vector<int> p(n);
    iota(p.begin(), p.end(), 0);
    check_wide(p, Type::JoinAsc);
    reverse(p.begin(), p.end());
    check_wide(p, Type::JoinDesc);
    for (int i = 0; i < n / 2; ++i) {
        p[i] = 2 * i + 1;
        p[n / 2 + i] = 2 * i;
    }
    check_wide(p, Type::Cut);

    for (int i = 0; i < n; ++i) p[i] = n / 2 + (i % 2 ? -(i + 1) / 2 : i / 2);
    Tree tree(p);
    assert((int)tree.nodes.size() == 2 * n - 1);
    int v = tree.root;
    for (int i = n - 1; i >= 1; --i) {
        const auto &node = tree.nodes[v];
        auto ids = tree.children(v);
        assert(node.l == 0 && node.r == i + 1 && ids.size() == 2);
        assert(node.type == (i % 2 ? Type::JoinDesc : Type::JoinAsc));
        const auto &leaf = tree.nodes[ids[1]];
        assert(leaf.type == Type::Leaf && leaf.l == i && leaf.mn == p[i] && leaf.parent == v);
        assert(tree.nodes[ids[0]].parent == v);
        v = ids[0];
    }
    assert(tree.nodes[v].type == Type::Leaf && tree.nodes[v].l == 0);
}
