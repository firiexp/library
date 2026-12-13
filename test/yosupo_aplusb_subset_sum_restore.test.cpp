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

int main() {
    enumerate({});
    enumerate({0, 0, 0});
    enumerate({0, 3, 5, 3});
    enumerate({0, 1, 63, 64, 65, 127, 128, 129, 64});
    check({INT_MAX, 0, 63, 64}, 127, true);
    check({64}, 128, false);
    check({1}, 2, false);
    mt19937 rng(816);
    for (int tc = 0; tc < 3000; ++tc) {
        vector<int> a(rng() % 13);
        for (int& w : a) w = rng() % 33;
        enumerate(a);
    }
    vector<int> large(1024, 1024);
    check(large, 1 << 20, true);
    check(large, (1 << 20) - 1, false);
    large.push_back(1);
    check(large, (1 << 20) + 1, true);
}
