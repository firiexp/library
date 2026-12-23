#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../util/basic/fastio.cpp"
#include "../math/combinatorics/subset_sum_counts.cpp"

void check(const vector<int>& weights, int t) {
    auto original = weights;
    vector<mint> expected(t + 1);
    expected[0] = 1;
    for (int w : weights) {
        for (int s = t; s >= w; --s) expected[s] += expected[s - w];
    }
    auto result = subset_sum_counts(weights, t);
    assert(result == expected && weights == original);
    if (weights.size() <= 14) {
        vector<mint> enumerated(t + 1);
        for (int mask = 0; mask < (1 << weights.size()); ++mask) {
            ll sum = 0;
            for (int i = 0; i < (int)weights.size(); ++i) if ((mask >> i) & 1) sum += weights[i];
            if (sum <= t) ++enumerated[sum];
        }
        assert(result == enumerated);
    }
}

void self_check() {
    assert(subset_sum_counts({0, 1, 1, 3}, 4) == vector<mint>({2, 4, 2, 2, 4}));
    for (int t : {0, 1, 2, 31, 32, 33, 63, 64, 65, 127, 128, 129, 256}) {
        check({}, t);
        check(vector<int>(100, 0), t);
        check(vector<int>(100, 1), t);
        check(vector<int>(100, 7), t);
        check({0, 0, 1, 1, 3, t + 1, INT_MAX}, t);
    }
    for (int n : {128, 129, 512}) {
        for (int t : {n - 1, n, n + 1}) {
            vector<int> w(n, 2);
            w[0] = 1;
            w[1] = 3;
            w.insert(w.end(), {INT_MAX, 0, 0, 1, 0, t, 0});
            check(w, t);
            w[0] = w[1] = 2;
            check(w, t);
        }
    }
    mt19937 rng(78);
    for (int n : {127, 128, 129, 151, 511}) {
        vector<int> weights(n + 2);
        weights[n + 1] = INT_MAX;
        for (int step : {1, 3, 8}) for (int bound : {1, 3, 5, 6, 19}) {
            for (int i = 0; i < n; ++i) weights[i] = step * (1 + rng() % bound);
            int sum = accumulate(weights.begin(), weights.end() - 1, 0);
            for (int limit : {sum / 2 - 1, sum / 2, sum / 2 + 1, sum, sum + 1}) {
                if (limit <= 2048) check(weights, limit);
            }
        }
    }
    for (int t : {0, 1, 2, 17, 1023}) {
        vector<int> weights(300);
        for (int& w : weights) w = t / 2 + 1 + rng() % (t / 2 + 1);
        check(weights, t);
        check(vector<int>(257, t), t);
    }
    for (int tc = 0; tc < 300; ++tc) {
        vector<int> weights(129 + rng() % 180);
        int step = 1 + rng() % 7;
        int limit = rng() % 550;
        for (int& w : weights) w = rng() % 2 ? step * (rng() % 5) : rng() % (limit + 1);
        check(weights, limit);
    }
    for (int tc = 0; tc < 1200; ++tc) {
        int n = tc < 400 ? rng() % 15 : 15 + rng() % 86;
        int t = rng() % 260;
        vector<int> weights(n);
        for (int& w : weights) w = rng() % (t + 10);
        check(weights, t);
    }
}

int main() {
    self_check();
}
