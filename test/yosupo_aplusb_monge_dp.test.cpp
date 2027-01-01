#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../dp/larsch.cpp"
#include "../dp/monotone_minima.cpp"

inline void check_offline(int h, int w, mt19937 &rng, bool triangular) {
    vector<vector<int>> a(h, vector<int>(w));
    vector<int> expected(h, -1);
    int best = 0;
    for (int row = 0; row < h && w > 0; ++row) {
        int end = triangular ? min(row + 1, w) : w;
        best += rng() % (end - best);
        for (int col = 0; col < end; ++col) a[row][col] = 1 + rng() % 10;
        a[row][best] = 0;
        if (best + 1 < end) a[row][best + 1] = 0;
        expected[row] = min_element(a[row].begin(), a[row].begin() + end) - a[row].begin();
    }
    auto select = [&](int row, int current, int candidate) {
        assert(0 <= current && current < candidate && candidate < w);
        assert(!triangular || current <= row);
        if (triangular && candidate > row) return false;
        return a[row][candidate] < a[row][current];
    };
    assert(monotone_minima(h, w, select) == expected);
}

template<class F>
inline long long check_online(int n, F cost) {
    vector<long long> dp(n + 1), expected(n + 1);
    long long calls = 0;
    int ready = 0;
    Larsch search(n, [&](int row, int col) {
        assert(0 <= row && row < n && 0 <= col && col <= row && col <= ready);
        ++calls;
        return dp[col] + cost(col, row + 1);
    });
    for (int to = 1; to <= n; ++to) {
        int best = 0;
        expected[to] = expected[0] + cost(0, to);
        for (int from = 1; from < to; ++from) {
            long long candidate = expected[from] + cost(from, to);
            if (candidate < expected[to]) {
                expected[to] = candidate;
                best = from;
            }
        }
        int from = search.next();
        assert(from == best);
        dp[to] = dp[from] + cost(from, to);
        assert(dp[to] == expected[to]);
        ++ready;
    }
    assert(search.next() == -1 && search.next() == -1);
    assert(calls <= 16LL * n);
    return calls;
}

inline void check_staircase(int n, mt19937 &rng) {
    struct Entry {
        const int x;
        bool operator<(const Entry &other) const { return x < other.x; }
    };
    vector<vector<Entry>> a(n);
    vector<int> delta(n);
    for (int &d : delta) d = int(rng() % (n + 1)) - n / 8;
    for (int row = 0; row < n; ++row) {
        int x = 0;
        for (int col = 0; col <= row; ++col) {
            delta[col] -= int(rng() % 3);
            x += delta[col];
            a[row].push_back({x});
        }
    }
    int ready = 0;
    Larsch search(n, [&](int row, int col) -> const Entry& {
        assert(0 <= col && col <= ready && col <= row && row < n);
        return a[row][col];
    });
    auto check = [&] {
        int best = search.next();
        assert(best == min_element(a[ready].begin(), a[ready].end()) - a[ready].begin());
    };
    for (; ready < n / 2; ++ready) check();
    auto copy = search;
    for (; ready < n; ++ready) {
        check();
        int best = copy.next();
        assert(best == min_element(a[ready].begin(), a[ready].end()) - a[ready].begin());
    }
    assert(copy.next() == -1 && search.next() == -1);
}

int main() {
    mt19937 rng(739);
    for (int h : {0, 1, 2, 3, 17, 32, 65}) {
        for (int w : {0, 1, 2, 7, 33, 64}) {
            for (int trial = 0; trial < 20; ++trial) {
                check_offline(h, w, rng, false);
                check_offline(h, w, rng, true);
            }
        }
    }
    for (int h : {1, 2, 7, 8, 9, 15, 16, 17, 4096, 65537}) {
        int levels = 0;
        for (int len = h; len; len /= 2) ++levels;
        for (int w : {1, 2, 3, 127, 4096}) {
            for (int col : {0, w / 2, w - 1}) {
                long long calls = 0;
                auto result = monotone_minima(h, w, [&](int row, int best, int candidate) {
                    ++calls;
                    assert(0 <= row && row < h && 0 <= best && best < candidate && candidate < w);
                    return abs(candidate - col) < abs(best - col);
                });
                assert(result == vector<int>(h, col));
                assert(calls <= 1LL * levels * (w - 1));
            }
            vector<int> columns(h);
            for (int& x : columns) x = rng() % w;
            sort(columns.begin(), columns.end());
            long long calls = 0;
            auto result = monotone_minima(h, w, [&](int row, int best, int candidate) {
                ++calls;
                assert(0 <= row && row < h && 0 <= best && best < candidate && candidate < w);
                int target = columns[row];
                return max(0, abs(candidate - target) - 1) < max(0, abs(best - target) - 1);
            });
            for (int i = 0; i < h; ++i) assert(result[i] == max(0, columns[i] - 1));
            assert(calls <= 1LL * levels * (w - 1));
        }
    }
    for (int n : {0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 255, 256, 257, 1024}) {
        check_online(n, [](int, int) { return 0; });
        check_online(n, [](int from, int to) {
            long long gap = to - from;
            return gap * gap;
        });
        for (int trial = 0; trial < 20; ++trial) {
            vector<long long> x(n + 1), y(n + 1), fee(n + 1);
            for (int i = 1; i <= n; ++i) {
                x[i] = x[i - 1] + rng() % 7;
                y[i] = y[i - 1] + rng() % 7;
                fee[i] = int(rng() % 201) - 100;
            }
            check_online(n, [&](int from, int to) {
                long long d = x[to] - y[from];
                return d * d + fee[from];
            });
        }
    }
    for (int n = 0; n <= 260; ++n) check_staircase(n, rng);
    for (int n : {1024, 4096, 16384, 65536, 262144}) {
        long long calls = 0;
        int ready = 0;
        Larsch search(n, [&](int row, int col) {
            assert(0 <= row && row < n && 0 <= col && col <= row && col <= ready);
            ++calls;
            long long gap = row + 1 - col;
            return col + gap * gap;
        });
        for (; ready < n; ++ready) {
            int best = search.next();
            assert(best == ready);
        }
        assert(search.next() == -1);
        assert(calls <= 16LL * n);
        cerr << n << ' ' << calls << ' ' << 1LL * n * (n + 1) / 2 << '\n';
    }
}
