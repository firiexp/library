#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../math/internal/matrix_product.cpp"
#include "../math/linear_algebra/matrix.cpp"
#include "../math/modular/modint_base.cpp"
#include "../math/modular/modint_arbitrary.cpp"

struct OrAnd {
    using T = bool;
    static T zero() { return false; }
    static T one() { return true; }
    static T mul(T a, T b) { return a && b; }
    static void add(T &a, T b) { a |= b; }
};

inline void shape_check() {
    using M = Matrix<SemiRing<ll>>;
    M a(3, 0), b(0, 4), c(3, 4);
    assert(b.height() == 0 && b.width() == 4);
    assert(b.to_vector().empty() && !(b == M()));
    assert(a.to_vector() == vector<vector<ll>>(3));
    assert(a * b == c);
    assert(M(0) * b == b && a * M(0) == a);
    a *= b;
    assert(a == c);
    iota(c.begin(), c.end(), 1);
    assert(&c[0][0] + 11 == &c[2][3]);
    assert(c[2].size() == 4 && c[2][3] == 12);
    assert(c + c - c == c);
    assert(c.to_vector()[1] == (vector<ll>{5, 6, 7, 8}));
    Matrix<OrAnd> x(3);
    x[0][1] = x[1][2] = true;
    auto y = x * x;
    assert(y[0][2] && !y[0][0] && !y[1][2]);
    assert(x.pow_apply(2, {false, false, true}) == (vector<bool>{true, false, false}));
    auto [power, sum] = x.pow_sum(3);
    assert(power == Matrix<OrAnd>(3));
    assert(sum == Matrix<OrAnd>::I(3) + x + y);
}

template<class T> inline void modulus_check(unsigned mod) {
    using M = Matrix<SemiRing<T>>;
    mt19937 rng(788 + mod);
    M a(2), b(2);
    for (auto &x : a) x.value() = mod - 1;
    b[1][0].value() = mod - 1;
    assert(a + b - b == a);
    auto [power, sum] = a.pow_sum(3);
    auto v = a.pow_apply(2, {T(-1), T(-1)});
    for (int i = 0; i < 2; ++i) {
        assert(v[i].value() == (mod - 4 % mod) % mod);
        for (int j = 0; j < 2; ++j) {
            assert(power[i][j].value() == (mod - 4 % mod) % mod);
            assert(sum[i][j].value() == unsigned(1 + (i == j)) % mod);
            assert((b - a)[i][j].value() == unsigned(i != 1 || j != 0) % mod);
        }
    }
    for (int n : {1, 4, 7, 8, 9, 16, 17}) {
        for (int p : {1, 2, 7, 8, 9, 10, 15, 16, 17, 18, 19, 64, 129}) {
            int m = rng() % 34;
            M a(n, p), b(p, m);
            for (int t = 0; t < 2; ++t) {
                for (T &x : a) x.value() = t ? mod - 1 : rng() % mod;
                for (T &x : b) x.value() = t ? mod - 1 : rng() % mod;
                auto result = a * b;
                for (int i = 0; i < n; ++i) for (int j = 0; j < m; ++j) {
                    ull s = 0;
                    for (int k = 0; k < p; ++k) s = (s + ull(a[i][k].value()) * b[k][j].value()) % mod;
                    assert(result[i][j].value() == s);
                }
            }
        }
    }
}

int main() {
    shape_check();
    for (unsigned m : {1u, 2u, 257u, 65521u, 998244353u, 1000000007u, 1u << 30,
                       2013265921u, 1u << 31, numeric_limits<unsigned>::max()}) {
        dynamic_modint<7>::set_mod(m);
        modulus_check<dynamic_modint<7>>(m);
    }
    modulus_check<modint<2013265921>>(2013265921);
    modulus_check<modint<4294967291u>>(4294967291u);
}
