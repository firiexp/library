#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../math/combinatorics/many_factorials.cpp"
#include "../fps/evaluation/sample_point_shift.cpp"

int main() {
    constexpr int direct_limit = 4000000;
    vector<mint> fact(direct_limit + 2, mint(1));
    for (int i = 1; i < (int)fact.size(); ++i) fact[i] = fact[i - 1] * mint(i);
    auto check = [&](const vector<ll> &ns) {
        auto saved = ns;
        auto result = many_factorials(ns);
        assert(result.size() == ns.size());
        for (int i = 0; i < (int)ns.size(); ++i) {
            mint expected = ns[i] >= ntt_mod ? mint(0) : fact[ns[i]];
            assert(result[i] == expected);
        }
        assert(ns == saved);
    };
    check({});
    check({ntt_mod, ntt_mod + 1LL, LLONG_MAX});
    for (int n : {0, 100, 99, 1000, 5, 999999, 1000000, 1, 1000001, 1000003, 20}) {
        check({n, ntt_mod, n, 0, LLONG_MAX});
    }
    check({direct_limit - 1, direct_limit, direct_limit - 1});
    check({direct_limit + 1, direct_limit, direct_limit - 1, direct_limit + 1});
    mt19937 rng(262);
    for (int rep = 0; rep < 1000; ++rep) {
        vector<ll> ns(rng() % 100);
        for (auto &n : ns) n = rng() % 5 == 0 ? ntt_mod + ll(rng()) : rng() % fact.size();
        check(ns);
    }
    for (int rep = 0; rep < 3; ++rep) {
        auto answer = many_factorials({ntt_mod - 1, 100, ntt_mod - 2, ntt_mod - 3, 100, ntt_mod});
        assert(answer == vector<mint>({-1, fact[100], 1, -mint(2).inv(), fact[100], 0}));
        check({0, 1, 1000000, 999999, 1000001});
    }
    vector<ll> ns;
    vector<mint> expected;
    for (int k : {513, 0, 255, 256, 257, 511, 512, 1, 255, 1025}) {
        ns.push_back(ntt_mod - 1 - k);
        expected.push_back((k % 2 ? mint(1) : mint(-1)) / fact[k]);
    }
    assert(many_factorials(ns) == expected);
    for (int w = 64; w <= 16384; w *= 2) {
        vector<ll> values;
        for (int x : {w, 8 * w, 128 * w, (direct_limit / w - 1) * w}) {
            for (int d : {-1, 0, 1, w / 2 - 1, w / 2, w / 2 + 1}) {
                int n = x + d;
                values.insert(values.end(), {n, n, n + 1, n + 2});
            }
        }
        check(values);
        reverse(values.begin(), values.end());
        check(values);
        for (auto &x : values) x = ntt_mod - 1 - x;
        auto upper = many_factorials(values);
        for (int i = 0; i < int(values.size()); ++i) {
            int n = ntt_mod - 1 - values[i];
            assert(upper[i] * fact[n] == (n & 1 ? mint(1) : mint(-1)));
        }
    }
    vector<ll> collisions;
    for (int i = 0; i < 3500; ++i) {
        ll n = 1021LL * i;
        collisions.insert(collisions.end(), {n, n + 2, n, n, n + 1, 0});
    }
    check(collisions);
    check({0, 2000000, 2000001, 2000002, 2000002, LLONG_MAX, 1});
    vector<ll> run{LLONG_MAX, ntt_mod, ntt_mod - 1, 0, 0, 1};
    for (int i = -8193; i <= 8193; ++i) {
        run.push_back(ntt_mod / 2 + i);
        if (i % 17 == 0) run.push_back(run.back());
    }
    auto result = many_factorials(run);
    assert(result[0] == mint(0) && result[1] == mint(0));
    assert(result[2] == mint(-1) && result[3] == mint(1));
    for (int i = 7; i < int(run.size()); ++i) {
        mint factor = run[i - 1] == run[i] ? 1 : run[i];
        assert(result[i] == result[i - 1] * factor);
    }
    vector<int> ids(run.size());
    iota(ids.begin(), ids.end(), 0);
    shuffle(ids.begin(), ids.end(), rng);
    vector<ll> perm;
    for (int i : ids) perm.push_back(run[i]);
    auto reordered = many_factorials(perm);
    for (int i = 0; i < int(ids.size()); ++i) assert(reordered[i] == result[ids[i]]);
}
