#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/unionfind/unionfind.cpp"

int main() {
    UnionFind empty(0);
    assert(as_const(empty).count() == 0);
    assert(empty.groups().empty());
    UnionFind fixed(6);
    assert((fixed.groups() == vector<vector<int>>{{0}, {1}, {2}, {3}, {4}, {5}}));
    auto check_merge = [&](int a, int b, int keep, int absorbed, int size, int components) {
        auto result = fixed.unite(a, b);
        assert(result.keep == keep && result.absorbed == absorbed);
        assert(bool(result) == (absorbed != -1));
        assert(fixed.root(a) == keep && fixed.root(b) == keep);
        assert(fixed.size(a) == size && fixed.count() == components);
    };
    check_merge(0, 0, 0, -1, 1, 6);
    check_merge(0, 1, 0, 1, 2, 5);
    check_merge(2, 3, 2, 3, 2, 4);
    check_merge(4, 2, 2, 4, 3, 3);
    assert((fixed.groups() == vector<vector<int>>{{0, 1}, {2, 3, 4}, {5}}));
    check_merge(0, 4, 2, 0, 5, 2);
    check_merge(1, 3, 2, -1, 5, 2);
    check_merge(5, 0, 2, 5, 6, 1);
    check_merge(0, 5, 2, -1, 6, 1);
    assert((fixed.groups() == vector<vector<int>>{{0, 1, 2, 3, 4, 5}}));

    UnionFind reordered(3);
    reordered.unite(2, 0);
    assert((reordered.groups() == vector<vector<int>>{{1}, {0, 2}}));

    mt19937 rng(414);
    {
        constexpr int n = 1 << 16;
        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        shuffle(order.begin(), order.end(), rng);
        UnionFind uf(n);
        for (int w = 1; w < n; w *= 2) {
            for (int i = 0; i < n; i += 2 * w) {
                auto m = uf.unite(order[i], order[i + w]);
                assert(m.keep == order[i] && m.absorbed == order[i + w]);
            }
            if (w != 1024 && 2 * w != n) continue;
            auto other = uf;
            vector<int> key(n);
            vector<vector<int>> expected;
            for (int i = 0; i < n; i += 2 * w) {
                auto &vs = expected.emplace_back(order.begin() + i, order.begin() + i + 2 * w);
                for (int v : vs) key[v] = order[i];
                sort(vs.begin(), vs.end());
            }
            sort(expected.begin(), expected.end(), [&](const auto &a, const auto &b) {
                return key[a[0]] < key[b[0]];
            });
            auto groups = other.groups();
            assert(groups == expected && other.count() == n / (2 * w));
            for (int i = n - 1; i >= 0; --i) {
                assert(other.size(order[i]) == 2 * w);
                assert(other.root(order[i]) == order[i - i % (2 * w)]);
            }
            auto again = uf.groups();
            assert(again == groups);
        }
    }

    for (int tc = 0; tc < 250; ++tc) {
        int n = 1 + rng() % 40;
        UnionFind uf(n);
        vector<int> label(n);
        iota(label.begin(), label.end(), 0);
        vector<long long> weight(n), sum(n);
        for (auto& x : weight) x = int(rng() % 2001) - 1000;
        sum = weight;
        for (int step = 0; step < 200; ++step) {
            int a = rng() % n, b = rng() % n;
            int ra = uf.root(a), rb = uf.root(b);
            bool same = label[a] == label[b];
            int keep = uf.size(a) >= uf.size(b) ? ra : rb;
            int absorbed = same ? -1 : (keep == ra ? rb : ra);
            auto result = uf.unite(a, b);
            assert(result.keep == keep && result.absorbed == absorbed);
            assert(bool(result) == !same);
            assert(uf.root(a) == keep && uf.root(b) == keep);
            if (result) sum[result.keep] += sum[result.absorbed];
            int old_label = label[b], new_label = label[a];
            for (int& value : label) if (value == old_label) value = new_label;
            set<int> components(label.begin(), label.end());
            assert(uf.count() == (int)components.size());
            vector<vector<int>> expected_groups;
            for (int component : components) {
                auto &members = expected_groups.emplace_back();
                for (int v = 0; v < n; ++v) if (label[v] == component) members.push_back(v);
            }
            auto groups = uf.groups();
            sort(groups.begin(), groups.end());
            sort(expected_groups.begin(), expected_groups.end());
            assert(groups == expected_groups);
            for (int v = 0; v < n; ++v) {
                long long expected = 0;
                int size = 0;
                for (int u = 0; u < n; ++u) {
                    if (label[u] == label[v]) expected += weight[u], ++size;
                }
                assert(sum[uf.root(v)] == expected);
                assert(uf.size(v) == size);
                assert(uf.same(a, v) == (label[a] == label[v]));
            }
        }
    }
}
