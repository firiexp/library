#define STANDALONE

#include <algorithm>
#include <cassert>
#include <limits>
#include <random>
#include <utility>
#include <vector>
using namespace std;

#include "../math/convolution/min_plus_convolution_argmin.cpp"
#include "../math/convolution/min_plus_convolution.cpp"
using ll = long long;

inline bool convex(const vector<ll> &a) {
    auto delta = [](ll x, ll y) {
        using U = unsigned long long;
        return pair<bool, U>{x >= y, U(x) - U(y)};
    };
    for (int i = 2; i < (int)a.size(); ++i)
        if (delta(a[i], a[i - 1]) < delta(a[i - 1], a[i - 2])) return false;
    return true;
}

inline void check(const vector<ll> &a, const vector<ll> &b) {
    auto original_a = a, original_b = b;
    vector<ll> expected;
    if (!a.empty() && !b.empty()) expected.assign(a.size() + b.size() - 1, numeric_limits<ll>::max());
    vector<int> first(expected.size(), -1), last(expected.size());
    for (int i = 0; i < (int)a.size(); ++i) for (int j = 0; j < (int)b.size(); ++j) {
        int k = i + j;
        ll v = a[i] + b[j];
        if (first[k] < 0 || v < expected[k]) first[k] = i;
        if (v <= expected[k]) last[k] = i;
        expected[k] = min(expected[k], v);
    }
    auto check_result = [&](const MinPlusArgmin<ll> &res, const vector<int> &index) {
        assert(res.argmin == index);
        assert(res.value == expected && res.argmin.size() == expected.size());
        for (int k = 0; k < (int)expected.size(); ++k) {
            int i = res.argmin[k], j = k - i;
            assert(0 <= i && i < (int)a.size() && 0 <= j && j < (int)b.size());
            assert(a[i] + b[j] == expected[k]);
        }
    };
    if (convex(b)) {
        assert(min_plus_convolution_arbitrary_convex(a, b) == expected);
        check_result(min_plus_argmin_arbitrary_convex(a, b), first);
    }
    if (convex(a)) {
        assert(min_plus_convolution_convex_arbitrary(a, b) == expected);
        check_result(min_plus_argmin_convex_arbitrary(a, b), last);
    }
    if (convex(a) && convex(b)) {
        assert(min_plus_convolution_convex_convex(a, b) == expected);
        check_result(min_plus_argmin_convex_convex(a, b), first);
    }
    assert(a == original_a && b == original_b);
}

struct Cost {
    ll value;
    Cost operator+(Cost other) const { return {value + other.value}; }
    bool operator<(Cost other) const { return value < other.value; }
};

int main() {
    vector<vector<ll>> arrays;
    for (int n = 0, count = 1; n <= 4; ++n, count *= 3) {
        for (int mask = 0; mask < count; ++mask) {
            vector<ll> a(n);
            int value = mask;
            for (auto &x : a) {
                x = value % 3 - 1;
                value /= 3;
            }
            arrays.push_back(a);
        }
    }
    for (const auto &a : arrays) for (const auto &b : arrays) check(a, b);
    mt19937 rng(350);
    for (int n = 0; n <= 25; ++n) for (int m = 0; m <= 25; ++m) for (int mode = 0; mode < 3; ++mode) {
        vector<ll> a(n), b(m);
        ll value = -30, diff = -20;
        for (auto &x : a) {
            x = value;
            diff += rng() % 4;
            value += diff;
        }
        value = -20;
        diff = -10;
        for (auto &x : b) {
            x = mode == 0 ? int(rng() % 101) - 50 : mode == 1 ? value : 0;
            diff += rng() % 4;
            value += diff;
        }
        check(a, b);
        check(b, a);
        reverse(a.begin(), a.end());
        reverse(b.begin(), b.end());
        check(a, b);
    }
    check(vector<ll>(1, -3), vector<ll>(1000, 5));
    check(vector<ll>(1000, 5), vector<ll>(1, -3));
    for (int n : {31, 32, 33, 34, 63, 64, 65, 129}) {
        for (int m : {6, 7, 33, 64, 128}) {
            vector<ll> a(n), b(m);
            check(a, b);
            for (auto &x : a) x = int(rng() % 13) - 6;
            for (int i = 0; i < m; ++i) b[i] = (i - m / 2) * (i - m / 2);
            check(a, b);
            check(b, a);
            a[n / 2] = -1000000;
            check(a, b);
        }
    }
    for (int n : {127, 128, 129, 2047, 2048, 2049, 4097}) {
        vector<ll> a(n), b(n + 1);
        for (ll &x : a) x = int(rng() % 101) - 50;
        for (int j = 0; j <= n; ++j) b[j] = (j - n / 3) * (j - n / 3);
        check(a, b);
        for (ll &x : a) x *= 100000000;
        check(b, a);
        if (n == 4097) {
            for (int i = 0; i < n; ++i) a[i] = b[i] + (i & 1) * 2;
            check(a, b);
        }
    }
    for (int m : {7, 8, 9, 10, 11, 127, 128}) {
        vector<ll> a(4099), b(m);
        for (int i = 0; i < int(a.size()); ++i) a[i] = 4 * i + (i % 3 == 0);
        for (int j = 0; j < m; ++j) b[j] = j * (j - 1) / 2 - 4 * j;
        check(a, b);
        check(b, a);
        reverse(a.begin(), a.end());
        reverse(b.begin(), b.end());
        check(a, b);
        check(b, a);
    }
    ll lo = numeric_limits<ll>::min(), hi = numeric_limits<ll>::max();
    vector<ll> edge{hi, lo, lo, lo, lo, lo, lo, hi};
    check(edge, vector<ll>(133));
    check(vector<ll>(133), edge);
    swap(edge[0], edge[1]);
    check(edge, vector<ll>(134));
    vector<Cost> a(8193), b(5001);
    for (Cost &x : a) x.value = (rng() % 64 == 0 ? -10 : 1);
    for (int j = 0; j < 5001; ++j) b[j].value = j * 3;
    auto res = min_plus_argmin_arbitrary_convex(a, b);
    for (int k = 0; k < 13193; ++k) {
        int r = min(k, 8192), l = max({0, k - 5000, r - 3});
        int w = l;
        for (int i = l + 1; i <= r; ++i)
            if (a[i].value - 3 * i < a[w].value - 3 * w) w = i;
        assert(res.argmin[k] == w && res.value[k].value == a[w].value + b[k - w].value);
    }
}
