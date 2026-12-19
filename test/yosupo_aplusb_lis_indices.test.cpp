#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;
#include "../util/basic/fastio.cpp"
#include "../dp/lis.cpp"
#include "../math/modular/modint_base.cpp"

template<class T>
void check(const vector<T> &a) {
    int n = a.size();
    for (bool strict : {false, true}) {
        int best = 0, count = 0, any = 0, all = -1;
        for (int mask = 0; mask < (1 << n); ++mask) {
            int previous = -1, length = 0;
            bool ok = true;
            for (int i = 0; i < n; ++i) if (mask >> i & 1) {
                if (previous >= 0)
                    ok &= strict ? a[previous] < a[i] : !(a[i] < a[previous]);
                previous = i;
                ++length;
            }
            if (ok) {
                if (length > best) best = length, count = 0, any = 0, all = -1;
                if (length == best) ++count, any |= mask, all &= mask;
            }
        }
        auto membership = lis_membership(a, strict);
        assert((int)membership.size() == n);
        for (int i = 0; i < n; ++i) {
            int expected = all >> i & 1 ? 2 : any >> i & 1 ? 1 : 0;
            assert(membership[i] == expected);
        }
        auto indices = lis_indices(a, strict);
        assert((int)indices.size() == best);
        assert(lis_length(a, strict) == best);
        assert(lis_count<long long>(a, strict) == make_pair(best, (long long)count));
        assert(lis_count<modint<2>>(a, strict) == make_pair(best, modint<2>(count)));
        assert(lis_count<modint<3>>(a, strict) == make_pair(best, modint<3>(count)));
        for (int i = 0; i < best; ++i) {
            assert(0 <= indices[i] && indices[i] < n);
            if (!i) continue;
            assert(indices[i - 1] < indices[i]);
            assert(strict ? a[indices[i - 1]] < a[indices[i]] : !(a[indices[i]] < a[indices[i - 1]]));
        }
    }
}

struct Value {
    int x;
    explicit Value(int x): x(x) {}
    bool operator<(const Value &other) const { return x < other.x; }
};

template<class T>
void check_dp(const vector<T>& a) {
    for (bool strict : {false, true}) {
        vector<int> dp(a.size(), 1);
        vector<modint<7>> counts(a.size(), 1);
        int best = 0;
        modint<7> total = a.empty() ? 1 : 0;
        for (int i = 0; i < (int)a.size(); ++i) {
            for (int j = 0; j < i; ++j) {
                if (strict ? a[j] < a[i] : !(a[i] < a[j])) {
                    if (dp[j] + 1 > dp[i]) dp[i] = dp[j] + 1, counts[i] = 0;
                    if (dp[j] + 1 == dp[i]) counts[i] += counts[j];
                }
            }
            if (dp[i] > best) best = dp[i], total = 0;
            if (dp[i] == best) total += counts[i];
        }
        assert(lis_length(a, strict) == best);
        auto indices = lis_indices(a, strict);
        assert((int)indices.size() == best);
        for (int i = 0; i < best; ++i) {
            int v = indices[i];
            assert(0 <= v && v < (int)a.size() && dp[v] == i + 1);
            if (i == 0) continue;
            int u = indices[i - 1];
            assert(u < v && (strict ? a[u] < a[v] : !(a[v] < a[u])));
        }
        vector<int> right(a.size(), 1), frequency(best + 1);
        for (int i = int(a.size()) - 1; i >= 0; --i) {
            for (int j = i + 1; j < (int)a.size(); ++j)
                if (strict ? a[i] < a[j] : !(a[j] < a[i]))
                    right[i] = max(right[i], right[j] + 1);
            if (dp[i] + right[i] == best + 1) ++frequency[dp[i]];
        }
        auto membership = lis_membership(a, strict);
        for (int i = 0; i < (int)a.size(); ++i) {
            int want = dp[i] + right[i] == best + 1 ? 1 + (frequency[dp[i]] == 1) : 0;
            assert(membership[i] == want);
        }
        assert(lis_count<modint<7>>(a, strict) == make_pair(best, total));
    }
}

int main() {
    for (int n = 0, count = 1; n <= 8; ++n, count *= 3) {
        for (int mask = 0; mask < count; ++mask) {
            vector<int> a(n);
            int x = mask;
            for (auto &v : a) v = x % 3, x /= 3;
            check(a);
        }
    }
    check(vector<int>{1, 3, 2, 4});
    check(vector<long long>{LLONG_MIN, LLONG_MAX, LLONG_MIN, 0, LLONG_MAX, LLONG_MAX});
    check(vector<string>{"b", "a", "a", "c", "b", "d"});
    check(vector<bool>{true, false, true, false, false, true});
    check(vector<Value>{Value(2), Value(1), Value(1), Value(3)});
    assert(lis_length(vector<int>{3, 1, 1, 2}) == 2);
    assert(lis_count<int>(vector<int>{3, 1, 1, 2}) == make_pair(2, 2));
    check_dp(vector<string>{string(4096, 'b'), string(4096, 'a'), string(4096, 'a'), string(4096, 'c')});
    mt19937 rng(275);
    for (int tc = 0; tc < 5000; ++tc) {
        vector<int> a(rng() % 100);
        for (int& x : a) x = (int)(rng() % 21) - 10;
        check_dp(a);
    }
    vector<int> ordered(200);
    iota(ordered.begin(), ordered.end(), -100);
    check_dp(ordered);
    for (int step : {-13, -1, 0, 1, 7, 17}) {
        auto periodic = ordered;
        for (int i = 0; i < 400; ++i) periodic.push_back((200 + i * step % 200) % 200 - 100);
        check_dp(periodic);
    }
    reverse(ordered.begin(), ordered.end());
    check_dp(ordered);
    check_dp(vector<int>(200, -1));
}
