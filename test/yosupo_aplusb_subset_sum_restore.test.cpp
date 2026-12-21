#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../dp/subset_sum_restore.cpp"
#include "../dp/subset_sum_restore.cpp"

void check(const vector<int>& a, int target, bool possible) {
    auto ids = subset_sum_restore(a, target);
    assert(bool(ids) == possible);
    if (!ids) return;
    if (!target) assert(ids->empty());
    long long sum = 0;
    int previous = -1;
    for (int i : *ids) {
        assert(previous < i && i < (int)a.size());
        previous = i;
        sum += a[i];
    }
    assert(sum == target);
}

void enumerate(const vector<int>& a) {
    int total = accumulate(a.begin(), a.end(), 0);
    vector<bool> possible(total + 2);
    for (int mask = 0; mask < (1 << a.size()); ++mask) {
        int sum = 0;
        for (int i = 0; i < (int)a.size(); ++i)
            if (mask >> i & 1) sum += a[i];
        possible[sum] = true;
    }
    for (int t = 0; t <= total + 1; ++t) check(a, t, possible[t]);
}

void compare(const vector<int>& a, int target) {
    vector<char> dp(target + 1);
    dp[0] = true;
    for (int w : a) {
        for (int s = target; s >= w; --s) dp[s] |= dp[s - w];
    }
    check(a, target, dp[target]);
}

int main() {
    enumerate({});
    enumerate({0, 0, 0});
    enumerate({0, 3, 5, 3});
    enumerate({3, 6, 3, 3, 12, 3, 6, 3, 3, 6, 3});
    enumerate({1, 1, 1, 2, 2, 4, 8, 2, 4, 1, 8, 1});
    enumerate({0, 1, 63, 64, 65, 127, 128, 129, 64});
    check({INT_MAX, 0, 63, 64}, 127, true);
    check({INT_MAX - 100, 80, 19}, INT_MAX, false);
    check({64}, 128, false);
    check({1}, 2, false);
    for (int w : {1, 63, 64, 65}) {
        for (int count : {1, 2, 3, 4, 7, 8, 9, 127, 128, 129, 1023}) {
            vector<int> a(count, w);
            check(a, w * count, true);
            check(a, w * count - 1, w == 1);
        }
    }
    vector<int> gaps(5000, 6);
    gaps.push_back(1);
    check(gaps, 513, false);
    gaps.push_back(2);
    check(gaps, 513, true);
    mt19937 rng(816);
    for (int tc = 0; tc < 3000; ++tc) {
        vector<int> a(rng() % 13);
        for (int& w : a) w = rng() % 33;
        enumerate(a);
    }
    for (int tc = 0; tc < 1500; ++tc) {
        vector<int> a(1 + rng() % 200);
        int unit = 1 + rng() % 9;
        for (int& w : a) w = unit * (1 << (rng() % 7));
        for (int i = 0; i < (int)a.size(); i += 9) a[i] = rng() % 130;
        compare(a, 64 * (1 + rng() % 20) + int(rng() % 3) - 1);
    }
    vector<int> large(1024, 1024);
    check(large, 1 << 20, true);
    check(large, (1 << 20) - 1, false);
    large.push_back(1);
    check(large, (1 << 20) + 1, true);
}
