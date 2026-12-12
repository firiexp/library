#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/unionfind/unionfind.cpp"
#include "../graph/matching/matroid_intersection.cpp"
#include "../math/gf2/xor_basis.cpp"

template<class Oracle1, class Oracle2, class Brute1, class Brute2>
void check(int n, Oracle1 oracle1, Oracle2 oracle2, Brute1 brute1, Brute2 brute2, int expected = -1) {
    int best = 0;
    for (int mask = 0; mask < (1 << n); ++mask) {
        if (brute1(mask) && brute2(mask)) best = max(best, __builtin_popcount(unsigned(mask)));
    }
    if (expected >= 0) assert(best == expected);
    auto verify = [&](const vector<int> &result) {
        int mask = 0;
        int previous = -1;
        for (int id : result) {
            assert(previous < id && id < n);
            mask |= 1 << id;
            previous = id;
        }
        assert(brute1(mask) && brute2(mask));
        assert(int(result.size()) == best);
    };
    verify(matroid_intersection(n, oracle1, oracle2));
    verify(matroid_intersection(n, oracle2, oracle1));
}

auto partition_oracle(const vector<int> &part, int classes) {
    return [&part, classes](const vector<int> &ids) {
        vector<bool> used(classes);
        for (int id : ids) {
            if (used[part[id]]) return false;
            used[part[id]] = true;
        }
        return true;
    };
}

auto brute_partition(const vector<int> &part) {
    return [&part](int mask) {
        for (int i = 0; i < int(part.size()); ++i) if (mask >> i & 1) {
            for (int j = 0; j < i; ++j) {
                if ((mask >> j & 1) && part[i] == part[j]) return false;
            }
        }
        return true;
    };
}

auto graphic_oracle(const vector<int> &from, const vector<int> &to, int vertices) {
    return [&from, &to, vertices](const vector<int> &ids) {
        UnionFind uf(vertices);
        for (int id : ids) if (!uf.unite(from[id], to[id])) return false;
        return true;
    };
}

auto brute_graphic(const vector<int> &from, const vector<int> &to, int vertices) {
    return [&from, &to, vertices](int mask) {
        vector<bool> reached(vertices);
        int components = 0;
        for (int v = 0; v < vertices; ++v) {
            if (reached[v]) continue;
            ++components;
            reached[v] = true;
            bool changed;
            do {
                changed = false;
                for (int i = 0; i < int(from.size()); ++i) {
                    if (!(mask >> i & 1) || reached[from[i]] == reached[to[i]]) continue;
                    reached[from[i]] = reached[to[i]] = true;
                    changed = true;
                }
            } while (changed);
        }
        return __builtin_popcount(unsigned(mask)) == vertices - components;
    };
}

auto linear_oracle(const vector<unsigned> &values) {
    return [&values](const vector<int> &ids) {
        XorBasis<unsigned> basis;
        for (int id : ids) if (!basis.add(values[id])) return false;
        return true;
    };
}

auto brute_linear(const vector<unsigned> &values) {
    return [&values](int mask) {
        for (int sub = mask; sub; sub = (sub - 1) & mask) {
            unsigned value = 0;
            for (int i = 0; i < int(values.size()); ++i) {
                if (sub >> i & 1) value ^= values[i];
            }
            if (value == 0) return false;
        }
        return true;
    };
}

int main() {
    {
        vector<int> from{0, 0, 1}, to{0, 1, 0};
        check(3, partition_oracle(from, 2), partition_oracle(to, 2),
              brute_partition(from), brute_partition(to), 2);
    }
    {
        vector<int> from{0, 0, 1, 2}, to{1, 1, 2, 2}, colors{0, 1, 0, 2};
        vector<unsigned> values{1, 2, 1, 0};
        auto forest = graphic_oracle(from, to, 3);
        auto brute_forest = brute_graphic(from, to, 3);
        check(4, partition_oracle(colors, 3), forest, brute_partition(colors), brute_forest, 2);
        check(4, linear_oracle(values), forest, brute_linear(values), brute_forest, 2);
    }
    mt19937 rng(740);
    for (int trial = 0; trial < 300; ++trial) {
        int n = rng() % 10;
        vector<int> from(n), to(n), colors(n);
        vector<unsigned> a(n), b(n);
        for (int i = 0; i < n; ++i) {
            from[i] = rng() % 5;
            to[i] = rng() % 5;
            colors[i] = rng() % 4;
            a[i] = rng() % 16;
            b[i] = rng() % 16;
        }
        auto forest = graphic_oracle(from, to, 5);
        auto brute_forest = brute_graphic(from, to, 5);
        check(n, partition_oracle(from, 5), partition_oracle(to, 5),
              brute_partition(from), brute_partition(to));
        check(n, partition_oracle(colors, 4), forest, brute_partition(colors), brute_forest);
        check(n, linear_oracle(a), forest, brute_linear(a), brute_forest);
        check(n, linear_oracle(a), linear_oracle(b), brute_linear(a), brute_linear(b));
    }
}
