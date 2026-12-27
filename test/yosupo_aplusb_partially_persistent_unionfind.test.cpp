#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/unionfind/partially_persistent_unionfind.cpp"

inline void check(int n, const vector<pair<int, int>>& updates) {
    PartiallyPersistentUnionFind uf(n);
    vector<vector<int>> snapshots(1, vector<int>(n));
    iota(snapshots[0].begin(), snapshots[0].end(), 0);
    for (int t = 0; t <= (int)updates.size(); ++t) {
        if (t > 0) {
            auto [u, v] = updates[t - 1];
            auto labels = snapshots.back();
            int from = labels[v], to = labels[u];
            replace(labels.begin(), labels.end(), from, to);
            snapshots.push_back(std::move(labels));
            int next = uf.unite(u, v);
            assert(next == t);
        }
        for (int u = 0; u < n; ++u) {
            for (int v = 0; v < n; ++v) {
                int first = 0;
                while (first <= t && snapshots[first][u] != snapshots[first][v]) ++first;
                assert(uf.same_time(u, v) == (first <= t ? first : -1));
            }
        }
    }

    for (int t = 0; t < (int)snapshots.size(); ++t) {
        const auto& labels = snapshots[t];
        for (int u = 0; u < n; ++u) {
            int r = uf.root(t, u);
            assert(0 <= r && r < n && labels[u] == labels[r]);
            assert(uf.size(t, u) == count(labels.begin(), labels.end(), labels[u]));
            for (int v = 0; v < n; ++v) {
                bool connected = labels[u] == labels[v];
                assert(uf.same(t, u, v) == connected);
                assert((r == uf.root(t, v)) == connected);
            }
        }
    }
}

inline void check_histories(int m) {
    constexpr int n = 1 << 16;
    mt19937 rng(571 + m);
    PartiallyPersistentUnionFind uf(n);
    vector<int> owner(n), joined(n);
    vector<vector<int>> times(m);
    iota(owner.begin(), owner.end(), 0);
    int last = 0;
    for (int i = m; i < n; ++i) {
        int j = rng() % m;
        int skip = rng() % 4 == 0 ? rng() % 10 : 0;
        for (int k = 0; k < skip; ++k) last = uf.unite(j, j);
        owner[i] = j;
        joined[i] = last = uf.unite(j, i);
        times[j].push_back(last);
    }
    for (int i = 0; i < 4 * n; ++i) {
        int u = i % n, v = rng() % n;
        int t = i < n ? joined[u] : (i < 2 * n ? max(0, joined[u] - 1) : int(rng() % (last + 1)));
        int root = t < joined[u] ? u : owner[u];
        int size = 1;
        if (root < m) {
            const auto &ts = times[root];
            size += upper_bound(ts.begin(), ts.end(), t) - ts.begin();
        }
        int first = owner[u] == owner[v] ? max(joined[u], joined[v]) : -1;
        if (u == v) first = 0;
        assert(uf.root(t, u) == root);
        assert(uf.size(t, u) == size);
        assert(uf.same_time(u, v) == first);
        assert(uf.same(t, u, v) == (first >= 0 && first <= t));
    }
    if (m > 1) {
        auto copy = uf;
        int t = copy.unite(0, 1);
        assert(t == last + 1 && copy.same_time(0, 1) == t);
        assert(uf.same_time(0, 1) == -1);
        assert(copy.size(t, 0) == uf.size(last, 0) + uf.size(last, 1));
        assert(copy.size(last, 1) == uf.size(last, 1));
    }
}

int main() {
    check(0, {});
    for (int m : {1, 8, 37}) check_histories(m);
    check(1, {{0, 0}, {0, 0}});
    check(6, {{0, 1}, {2, 3}, {2, 4}, {2, 3}, {1, 4}, {0, 5}});
    check(9, {{0, 1}, {2, 3}, {1, 0}, {3, 1}, {4, 5}, {6, 7}, {4, 6}, {0, 7}});

    {
        constexpr int n = 1 << 15;
        PartiallyPersistentUnionFind uf(n);
        vector<int> times{0};
        for (int d = 1; d < n; d *= 2) {
            int last = 0;
            for (int i = 0; i < n; i += 2 * d) {
                last = uf.unite(i, i + d);
                assert(uf.size(last - 1, i + d) == d);
                assert(uf.size(last, i) == 2 * d);
                assert(uf.same_time(i, i + d) == last);
                last = uf.unite(i + d, i);
            }
            times.push_back(last);
        }
        int size = 1;
        for (int t : times) {
            for (int v = 0; v < n; ++v) {
                assert(uf.size(t, v) == size);
                assert(uf.root(t, v) == v - v % size);
            }
            size *= 2;
        }
    }
    mt19937 rng(738);
    for (int trial = 0; trial < 200; ++trial) {
        int n = 1 + rng() % 16;
        vector<pair<int, int>> updates(32);
        for (auto& [u, v] : updates) {
            u = rng() % n;
            v = rng() % n;
        }
        check(n, updates);
    }
}
