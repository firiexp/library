#define STANDALONE

#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <numeric>
#include <random>
#include <tuple>
#include <utility>
#include <vector>
using namespace std;
#include "../datastructure/unionfind/range_parallel_unionfind.cpp"

void check(int n, mt19937& rng) {
    RangeParallelUnionFind uf(n), without_callback(n);
    vector<int> label(n);
    iota(label.begin(), label.end(), 0);
    vector<long long> weights(n), sum(n);
    for (int i = 0; i < n; ++i) sum[i] = weights[i] = (int)(rng() % 21) - 10;
    int count = n, total_callbacks = 0;
    long long answer = 0;
    array<int, 3> previous{0, 0, 0};
    for (int step = 0; step < 120; ++step) {
        int k = rng() % (n + 1);
        int a = rng() % (n - k + 1), b = rng() % (n - k + 1);
        if (step % 7 == 0) tie(a, b, k) = tie(previous[0], previous[1], previous[2]);
        previous = {a, b, k};
        int callbacks = 0;
        int merged = uf.unite_range(a, b, k, [&](int keep, int absorbed) {
            assert(uf.root(keep) == keep && uf.root(absorbed) == absorbed);
            assert(!uf.same(keep, absorbed));
            long long s = 0, t = 0;
            for (int v = 0; v < n; ++v) {
                if (uf.same(v, keep)) s += weights[v];
                if (uf.same(v, absorbed)) t += weights[v];
            }
            assert(sum[keep] == s && sum[absorbed] == t);
            answer += sum[keep] * sum[absorbed];
            sum[keep] += sum[absorbed];
            ++callbacks;
        });
        int expected_merges = 0;
        for (int i = 0; i < k; ++i) {
            int keep = label[a + i], absorbed = label[b + i];
            if (keep == absorbed) continue;
            for (int& x : label) if (x == absorbed) x = keep;
            ++expected_merges;
        }
        assert(merged == expected_merges && callbacks == merged);
        assert(without_callback.unite_range(a, b, k) == merged);
        count -= merged;
        total_callbacks += callbacks;
        assert(uf.count() == count && without_callback.count() == count);
        assert(total_callbacks <= max(0, n - 1));
        long long expected_answer = 0;
        for (int v = 0; v < n; ++v) {
            assert(uf.root(uf.root(v)) == uf.root(v));
            int size = 0;
            for (int u = 0; u < n; ++u) {
                bool same = label[u] == label[v];
                assert(uf.same(u, v) == same && without_callback.same(u, v) == same);
                size += same;
                if (u < v && same) expected_answer += weights[u] * weights[v];
            }
            assert(uf.size(v) == size && without_callback.size(v) == size);
        }
        assert(answer == expected_answer);
    }
}

void check_periods(int n, mt19937 &rng) {
    RangeParallelUnionFind uf(n);
    vector<int> label(n);
    iota(label.begin(), label.end(), 0);
    int components = n;
    auto check_range = [&](int a, int b, int k) {
        int calls = 0;
        int got = uf.unite_range(a, b, k, [&](int keep, int absorbed) {
            assert(keep != absorbed && uf.root(keep) == keep && uf.root(absorbed) == absorbed);
            assert(uf.count() == components - calls);
            ++calls;
        });
        int expected = 0;
        for (int i = 0; i < k; ++i) {
            int x = label[a + i], y = label[b + i];
            if (x != y) {
                for (int &v : label) if (v == y) v = x;
                ++expected;
            }
        }
        components -= expected;
        assert(got == expected && calls == expected && uf.count() == components);
        vector<int> size(n);
        for (int v : label) ++size[v];
        for (int v = 0; v < n; ++v) {
            assert(label[uf.root(v)] == label[v]);
            assert(uf.size(v) == size[label[v]]);
        }
    };
    for (int k : {0, 1, 3, 4, 5, 15, 16, 17, 63, 64, 65, 255, 256, 257}) {
        check_range(65, 1, k);
        check_range(1, 65, k);
    }
    for (int p : {64, 32, 8, 4, 2, 1}) {
        for (int i = 0; i < 50; ++i) {
            int a = 1 + rng() % (n / 4);
            int b = a + p * (1 + rng() % (n / (2 * p)));
            int k = rng() % (n - b + 1);
            check_range(a, b, k);
            check_range(b, a, k);
        }
        check_range(1, 1 + p, n - p - 1);
    }
    auto copy = uf;
    auto merged = copy.unite(0, 1);
    assert(merged && copy.count() == 1 && uf.count() == 2);
    check_range(0, 1, n - 1);
}

int main() {
    RangeParallelUnionFind empty(0);
    int merged = empty.unite_range(0, 0, 0);
    assert(!merged && empty.count() == 0);
    RangeParallelUnionFind pair_uf(2);
    long long sum[] = {LLONG_MIN, LLONG_MAX};
    merged = pair_uf.unite_range(1, 0, 1, [&](int a, int b) { sum[a] += sum[b]; });
    assert(merged == 1 && sum[pair_uf.root(0)] == -1);
    RangeParallelUnionFind small(3);
    auto first = small.unite(0, 1);
    auto second = small.unite(2, 1);
    auto repeated = small.unite(2, 0);
    assert(first.keep == 0 && first.absorbed == 1);
    assert(second.keep == 0 && second.absorbed == 2);
    assert(!repeated && repeated.keep == 0 && small.count() == 1);
    mt19937 rng(128);
    for (int n : {1023, 1024, 1025, 4097}) check_periods(n, rng);
    for (int n = 0; n <= 65; ++n) check(n, rng);
    for (int tc = 0; tc < 150; ++tc) check(rng() % 66, rng);
    RangeParallelUnionFind uf(65);
    assert(uf.unite_range(0, 65, 0) == 0);
    assert(uf.unite_range(0, 0, 65) == 0);
    assert(uf.unite_range(0, 1, 64) == 64);
    assert(uf.count() == 1 && uf.size(64) == 65);
    for (int k = 0; k <= 64; ++k) assert(uf.unite_range(0, 65 - k, k) == 0);
}
