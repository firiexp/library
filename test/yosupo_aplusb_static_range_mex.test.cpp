#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/range_statistics/static_range_mex.cpp"

template<class T>
int brute(const vector<T>& a, int l, int r) {
    set<T> values(a.begin() + l, a.begin() + r);
    int mex = 0;
    while (values.count(mex)) ++mex;
    return mex;
}

template<class T>
void check(const vector<T>& a, mt19937& rng) {
    vector<pair<int, int>> queries;
    int n = (int)a.size();
    for (int l = 0; l <= n; ++l) {
        for (int r = l; r <= n; ++r) queries.emplace_back(l, r);
    }
    queries.emplace_back(0, n);
    queries.emplace_back(n, n);
    shuffle(queries.begin(), queries.end(), rng);
    auto original = queries;
    auto saved = a;
    auto result = static_range_mex(a, queries);
    assert(result.size() == queries.size());
    assert(a == saved && queries == original);
    for (int i = 0; i < (int)queries.size(); ++i) {
        assert(result[i] == brute(a, queries[i].first, queries[i].second));
    }
    assert(static_range_mex(a, {}).empty());
}

int main() {
    mt19937 rng(407);
    vector<int> a{0, 1, 0, 2};
    vector<pair<int, int>> queries{ {0, 4}, {0, 0}, {1, 3}, {0, 1}, {0, 4}, {3, 4}, {1, 2}};
    assert(static_range_mex(a, queries) == vector<int>({3, 0, 2, 1, 3, 0, 0}));
    vector<int> values(64);
    iota(values.begin(), values.end(), 0);
    vector<pair<int, int>> ranges{{0, 64}, {0, 0}, {64, 64}, {0, 1}, {1, 64}, {0, 63}, {0, 64}, {0, 2}, {2, 2}};
    for (int q : {7, 8, 9}) {
        vector<pair<int, int>> part(ranges.begin(), ranges.begin() + q);
        for (int pass = 0; pass < 2; ++pass) {
            if (pass == 1) sort(part.begin(), part.end(), [](auto x, auto y) { return x.second < y.second; });
            vector<int> expected;
            for (auto [l, r] : part) expected.push_back(brute(values, l, r));
            assert(static_range_mex(values, part) == expected);
        }
    }
    check(vector<int>{}, rng);
    check(vector<int>{0, 1, 2, 3, 4, 5}, rng);
    check(vector<int>{5, 4, 3, 2, 1, 0}, rng);
    check(vector<int>{0, 0, 0, 0}, rng);
    check(vector<long long>{LLONG_MIN, 0, LLONG_MAX, 1, -1}, rng);
    for (int width : {1, 2, 3, 31, 32, 33, 63, 64, 65, 127, 128, 129, 252, 255, 256, 257, 511, 512}) {
        int left = 7, end = left + width;
        vector<long long> v(end + 3, LLONG_MIN);
        iota(v.begin() + left, v.begin() + end, 0LL);
        shuffle(v.begin() + left, v.begin() + end, rng);
        vector<pair<int, int>> qs;
        for (int i = left; i <= end; ++i) qs.emplace_back(left, i);
        vector<int> prefix;
        int mex = 0;
        vector<char> seen(width + 1);
        for (int r = left; r <= end; ++r) {
            if (r > left) seen[v[r - 1]] = true;
            while (seen[mex]) ++mex;
            prefix.push_back(mex);
        }
        assert(static_range_mex(v, qs) == prefix);
        reverse(qs.begin(), qs.end());
        reverse(prefix.begin(), prefix.end());
        assert(static_range_mex(v, qs) == prefix);
        qs.emplace_back(left + 1, end);
        qs.emplace_back(0, end);
        qs.emplace_back(end, end);
        prefix.push_back(v[left]);
        prefix.push_back(width);
        prefix.push_back(0);
        assert(static_range_mex(v, qs) == prefix);
        vector<pair<int, int>> sparse{{left, end}, {left, end - 1}, {left, left}};
        assert(static_range_mex(v, sparse) == vector<int>({width, int(v[end - 1]), 0}));
    }
    check(vector<unsigned long long>{ULLONG_MAX, 0, 1, 2, ULLONG_MAX - 1}, rng);
    vector<signed char> small(128);
    iota(small.begin(), small.end(), 0);
    assert(static_range_mex(small, {{0, 128}, {1, 128}, {0, 127}}) == vector<int>({128, 0, 127}));
    vector<__int128_t> wide{0, __int128_t(1) << 90, 2, 1, -(__int128_t(1) << 90)};
    assert(static_range_mex(wide, {{0, 5}, {2, 3}, {0, 2}}) == vector<int>({3, 0, 1}));
    vector<int> alphabet{-1, 0, 1, 2, 100};
    for (int n = 0, count = 1; n <= 6; ++n, count *= (int)alphabet.size()) {
        for (int mask = 0; mask < count; ++mask) {
            vector<int> values(n);
            int x = mask;
            for (auto& value : values) {
                value = alphabet[x % alphabet.size()];
                x /= alphabet.size();
            }
            check(values, rng);
        }
    }
    for (int tc = 0; tc < 200; ++tc) {
        int n = rng() % 70;
        vector<long long> values(n);
        for (auto& x : values) x = (int)(rng() % (n + 10)) - 4;
        if (tc % 3 == 0) for (int i = 0; i < n; ++i) values[i] = i;
        check(values, rng);
    }
}
