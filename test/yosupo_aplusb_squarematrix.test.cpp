#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../math/linear_algebra/squarematrix.cpp"
#include "../math/modular/modint_base.cpp"
#include "../math/modular/modint_arbitrary.cpp"

template<class T, size_t N>
inline void check() {
    using M = SquareMatrix<SemiRing<T>, N>;
    using Row = typename M::ar;
    unsigned m = T::get_mod();
    mt19937 rng(812 + m);
    auto product = [&](const M &a, const M &b, size_t n) {
        M c;
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = 0; j < n; ++j) {
                ull v = 0;
                for (size_t k = 0; k < n; ++k) v = (v + ull(a[i][k].value()) * b[k][j].value()) % m;
                c[i][j].value() = v;
            }
        }
        return c;
    };
    for (size_t n : {size_t(0), N / 2, N}) {
        for (size_t terms : {size_t(0), n * n / 32, n * n / 32 + 1, n * n}) {
            M a, b;
            for (size_t i = 0; i < N; ++i) {
                for (size_t j = 0; j < N; ++j) {
                    if (i >= n || j >= n || i * n + j < terms) a[i][j].value() = m - 1;
                    b[i][j].value() = (rng() & 1) ? m - 1 : rng() % m;
                }
            }
            M expected = product(a, b, n);
            M copy = a;
            auto &result = copy.mul_assign(b, n);
            assert(&result == &copy && copy.A == expected.A);
            auto square = product(a, a, n);
            copy = a;
            copy.mul_assign(copy, n);
            assert(copy.A == square.A);
            assert(a.pow(0, n).A == M::I(n).A);
            assert(a.pow(1, n).A == product(a, M::I(n), n).A);
            assert(a.pow(2, n).A == square.A);
            assert(a.pow(3, n).A == product(square, a, n).A);
            auto [power, sum] = a.pow_sum(3, n);
            assert(power.A == product(square, a, n).A);
            auto s = M::I(n);
            for (size_t i = 0; i < n; ++i)
                for (size_t j = 0; j < n; ++j)
                    s[i][j].value() = (ull(s[i][j].value()) + a[i][j].value() + square[i][j].value()) % m;
            assert(sum.A == s.A);
            auto diff = a - b;
            assert((diff + b).A == a.A);
            for (size_t i = 0; i < N; ++i)
                for (size_t j = 0; j < N; ++j)
                    assert(diff[i][j].value() == (ull(a[i][j].value()) + m - b[i][j].value()) % m);
            if (n == N && n) {
                assert((a * b).A == expected.A);
                Row v = a[0];
                assert(v * b == expected[0]);
                auto &ref = (v *= b);
                assert(&ref == &v && v == expected[0]);
            }
        }
    }
}

int main() {
    using U = SquareMatrix<SemiRing<ull>, 4>;
    U block = U::I();
    block[0][1] = 1;
    block[2][0] = block[1][2] = 17;
    for (ll k : {0LL, 1LL, 2LL, 3LL, 4LL, 6LL, 15LL, 1LL << 62, numeric_limits<ll>::max()}) {
        U expected = U::I(2);
        expected[0][1] = k;
        assert(block.pow(k, 2).A == expected.A);
    }
    using Boolean = SquareMatrix<SemiRing<bool>, 4>;
    Boolean a = Boolean::I();
    a[0][1] = a[1][2] = true;
    auto b = a.pow(3);
    assert(b[0][2] && !b[0][3] && b[1][1]);
    check<modint<1>, 0>();
    check<modint<1>, 7>();
    check<modint<97>, 7>();
    check<modint<2013265921>, 7>();
    check<modint<998244353>, 65>();
    check<modint<2013265921>, 65>();
    check<modint<4294967291u>, 37>();
    for (uint m : {1u, 2u, 65521u, 998244353u, 2013265921u, 1u << 31, numeric_limits<uint>::max()}) {
        dynamic_mint::set_mod(m);
        check<dynamic_mint, 33>();
    }
}
