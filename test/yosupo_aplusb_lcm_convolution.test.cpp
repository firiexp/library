#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
inline constexpr int MOD = 998244353;

#include "../math/convolution/lcm_transform.cpp"
#include "../math/convolution/gcd_transform.cpp"
#include "../math/modular/modint.cpp"

template<class T>
inline void check_transform(vector<T> a) {
    auto original = a;
    vector<T> expected(a.size());
    if (!a.empty()) expected[0] = a[0];
    for (int i = 1; i < (int)a.size(); ++i) {
        for (int j = i; j < (int)a.size(); j += i) expected[j] += a[i];
    }
    lcm_transform(a);
    assert(a == expected);
    lcm_itransform(a);
    assert(a == original);
    lcm_itransform(a);
    lcm_transform(a);
    assert(a == original);
}

template<class T>
inline void check(const vector<T>& a, const vector<T>& b, int limit) {
    vector<T> expected(limit + 1);
    for (int i = 1; i < (int)a.size(); ++i) {
        for (int j = 1; j < (int)b.size(); ++j) {
            int k = lcm(i, j);
            if (k <= limit) expected[k] += a[i] * b[j];
        }
    }
    assert(lcm_convolution(a, b, limit) == expected);
    assert(lcm_convolution(b, a, limit) == expected);
    check_transform(a);
    check_transform(b);
}

struct Coefficient {
    int x;
    explicit Coefficient(int v) : x(v) {}
    Coefficient(Coefficient &&) = default;
    void operator+=(const Coefficient &a) { x += a.x; }
    void operator-=(const Coefficient &a) { x -= a.x; }
};

template<class T>
inline void check_blocks(int n) {
    vector<T> a(n + 1);
    for (int i = 0; i <= n; ++i) a[i] = i % 23 - 11;
    check_transform(a);
    vector<T> expected(n + 1);
    for (int i = 1; i <= n; ++i)
        for (int j = i; j <= n; j += i) expected[j] += a[i];
    for (int i = 1; i <= n; ++i) expected[i] *= expected[i];
    for (int i = 1; i <= n; ++i)
        for (int j = 2 * i; j <= n; j += i) expected[j] -= expected[i];
    assert(lcm_convolution(a, a, n) == expected);
}

int main() {
    vector<Coefficient> v;
    for (int i = 0; i <= (1 << 18); ++i) v.emplace_back(i % 7);
    lcm_transform(v);
    assert(v[12].x == 1 + 2 + 3 + 4 + 6 + 5);
    lcm_itransform(v);
    for (int i = 0; i < int(v.size()); ++i) assert(v[i].x == i % 7);

    check_blocks<mint>((1 << 18) - 1);
    check_blocks<mint>(1 << 18);
    check_blocks<ll>((1 << 19) + 97);
    vector<ll> large((1 << 21) + 88);
    large[0] = -42;
    large[1] = 4;
    large[39] = -8;
    large[5003] = 3;
    auto original = large;
    lcm_transform(large);
    assert(large[0] == -42);
    for (int i = 1; i < int(large.size()); ++i)
        assert(large[i] == 4 - 8 * (i % 39 == 0) + 3 * (i % 5003 == 0));
    lcm_itransform(large);
    assert(large == original);
    for (int limit : {0, 1, 2, 3, 5, 6, 12, 64, 100}) {
        check<ll>({}, {}, limit);
        check<ll>({123}, {456}, limit);
        check<ll>({}, {9, 2, -3}, limit);
        check<ll>({99, 0, 2}, {-99, 0, 0, 3}, limit);
        check<ll>({99, -2}, {-99, 3}, limit);
    }
    assert(lcm_convolution(vector<ll>{99, 0, 2}, vector<ll>{-99, 0, 0, 3}, 6)[6] == 6);
    mt19937 rng(395);
    for (int trial = 0; trial < 1500; ++trial) {
        vector<ll> a(rng() % 100), b(rng() % 100);
        for (auto& x : a) x = (int)(rng() % 21) - 10;
        for (auto& x : b) x = (int)(rng() % 21) - 10;
        int limit = rng() % 150;
        check(a, b, limit);
        check(vector<mint>(a.begin(), a.end()), vector<mint>(b.begin(), b.end()), limit);
    }
}
