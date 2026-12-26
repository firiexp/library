#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
inline constexpr int MOD = 998244353;

#include "../math/combinatorics/factorial.cpp"
#include "../math/modular/modint_arbitrary.cpp"

template <class Mint>
inline void check_prime_tables(const Factorial<Mint> &f) {
    Mint fact = 1;
    for (int i = 0; i <= f.max_n(); ++i) {
        if (i) fact *= Mint(i);
        assert(f.fact(i) == fact);
        assert(f.fact(i) * f.inv_fact(i) == Mint(1));
        if (i) assert(f.inv(i) * Mint(i) == Mint(1));
    }
}

template <class Mint>
inline void check_combinations(const Factorial<Mint> &f) {
    mt19937 rng(223);
    for (int tc = 0; tc < 1000; ++tc) {
        int n = rng() % (f.max_n() + 1);
        int k = min(n, int(rng() % 20));
        Mint p = 1, denom = 1;
        for (int i = 0; i < k; ++i) {
            p *= Mint(n - i);
            denom *= Mint(i + 1);
        }
        assert(f.P(n, k) == p);
        assert(f.C(n, k) == p / denom);
        assert(f.H(n - k + 1, k) == p / denom);
    }
    assert(f.C(-1, 0) == Mint(0) && f.C(2, 3) == Mint(0));
    assert(f.P(2, -1) == Mint(0) && f.H(0, 1) == Mint(0));
    assert(f.H(0, 0) == Mint(1));
    assert(f.inv(0) == Mint(0) && f.inv(-1) == Mint(0));
    assert(f.inv_fact(-1) == Mint(0));
    for (int i = 0; i < 20; ++i) {
        assert(f[i] == f.fact(i));
        assert(f[-i] == f.inv_fact(i));
        assert(f.fact(-i) == f.inv_fact(i));
    }
}

inline void check_large_extensions() {
    constexpr int block = 5000000;
    Factorial<> f(block - 1);
    check_prime_tables(f);
    f.ensure(2 * block - 1);
    check_prime_tables(f);
    int before = f.max_n();
    Factorial<> shared;
    shared.ensure(-1);
    shared.ensure(10);
    assert(shared.max_n() == before);
    for (int i = before + 1; i <= before + 64; ++i) f.ensure(i);
    check_combinations(f);
    assert(shared.max_n() == before + 64);
}

inline void check_small_extensions() {
    using Mint = modint<1000000007>;
    Factorial<Mint> f;
    for (int i = 0; i <= 1000; ++i) {
        f.ensure(i);
        assert(f.max_n() == i);
    }
    for (int i = 1064; i <= 2024; i += 64) f.ensure(i);
    check_prime_tables(f);
    check_combinations(f);
}

template <uint P>
inline void check_prime_past_mod(int initial, int n) {
    using Mint = modint<P>;
    Factorial<Mint> f(initial);
    vector<Mint> old(initial + 1);
    for (int i = 0; i <= initial; ++i) old[i] = f.inv_fact(i);
    f.ensure(n);
    assert(f.max_n() == max(initial, n));
    Mint fact = 1;
    for (int i = 0; i <= min(n, int(P) + 64); ++i) {
        if (i) fact *= Mint(i);
        assert(f.fact(i) == fact);
        if (uint(i) < P) {
            assert(f.fact(i) * f.inv_fact(i) == Mint(1));
            if (i) assert(Mint(i) * f.inv(i) == Mint(1));
        } else {
            assert(f.fact(i) == Mint(0) && f.inv_fact(i) == Mint(0));
            if (i % P == 0) assert(f.inv(i) == Mint(0));
            else assert(Mint(i) * f.inv(i) == Mint(1));
        }
        if (i <= initial) assert(f.inv_fact(i) == old[i]);
    }
}

template <uint P>
inline void check_composite(int initial, int n) {
    using Mint = modint<P>;
    Factorial<Mint> f(initial);
    f.ensure(n);
    assert(f.max_n() == max(initial, n));
    Mint fact = 1;
    for (int i = 0; i <= n; ++i) {
        if (i) fact *= Mint(i);
        assert(f.fact(i) == fact);
    }
}

inline void check_periodic_inverses() {
    using Mint = modint<5>;
    Factorial<Mint> f;
    for (int n : {0, 30}) {
        f.ensure(n);
        assert(f.inv(-1) == Mint(0));
        for (int k = 0; k <= 25; ++k) {
            if (k % 5 == 0) assert(f.inv(k) == Mint(0));
            else assert(Mint(k) * f.inv(k) == Mint(1));
        }
        assert(f.inv(INT_MAX) == Mint(3));
        assert(f.max_n() == max(n, 4));
    }
    assert(f.inv_fact(0) == Mint(1));
    for (int k = 5; k <= 25; ++k) assert(f.inv_fact(k) == Mint(0));
}

inline void check_dynamic_mod() {
    using M = dynamic_mint;
    using Other = dynamic_modint<42>;
    M::set_mod(17);
    Other::set_mod(11);
    const Factorial<M> f(15), shared;
    Factorial<Other> other(10);
    assert(f.fact(5).value() == 1 && f.inv(5).value() == 7);
    M::set_mod(13);
    assert(shared.max_n() == 0);
    auto f5 = f.fact(5), inv5 = shared.inv(5);
    assert(f5.value() == 3 && inv5.value() == 8);
    assert(f.max_n() == 5 && other.max_n() == 10 && other.fact(10).value() == 10);
    M::set_mod(13);
    assert(shared.max_n() == 5);
    for (uint mod : {1U, 8U, 25U, 1000000008U, 1U << 31}) {
        M::set_mod(mod);
        ull product = 1 % mod;
        for (int n = 0; n < 500; ++n) {
            if (n) product = product * n % mod;
            assert(shared.fact(n).value() == product);
        }
    }
    for (uint mod : {2U, 3U, 5U, 13U, 17U, 257U, 65537U, 998244353U, 2147483647U, 17U}) {
        M::set_mod(mod);
        vector<ull> row(254);
        row[0] = 1;
        ull fact = 1;
        for (int n = 0; n <= 252; ++n) {
            if (n) fact = fact * n % mod;
            auto fn = f.fact(n);
            assert(fn.value() == fact);
            if (uint(n) < mod) {
                assert(shared.inv_fact(n).value() * fact % mod == 1);
                assert(f[-n] == shared.inv_fact(n));
                assert(f.max_n() == n);
            } else {
                assert(f.inv_fact(n) == M(0));
            }
            assert(ull(n) * f.inv(n).value() % mod == (n % mod != 0));
            for (int k = 0; k <= n; ++k) {
                if (uint(min(k, n - k)) < mod) assert(f.large_C(n, k).value() == row[k]);
                if (uint(n) < mod) assert(f.C(n, k).value() == row[k]);
            }
            for (int i = n + 1; i > 0; --i) row[i] = (row[i] + row[i - 1]) % mod;
        }
        assert(f.fact(INT_MIN) == M(0) && f[INT_MIN] == M(0));
        assert(f.inv_fact(INT_MIN) == M(0) && f.inv(INT_MIN) == M(0));
        assert(f.fact(INT_MAX) == M(0) && f.inv_fact(INT_MAX) == M(0));
        if (mod <= 257) {
            shared.ensure(INT_MAX);
            assert(f.max_n() == INT_MAX && f.inv_fact(int(mod - 1)).value() == mod - 1);
        }
        uint residue = LLONG_MAX % mod;
        ull choose = ull(residue) * (residue ? residue - 1 : 0) / 2;
        if (mod > 2) assert(f.large_C(LLONG_MAX, 2).value() == choose % mod);
    }
    M::set_mod(1000000007);
    shared.ensure(5000020);
    assert(shared.fact(50) * f.inv_fact(50) == M(1));
    M::set_mod(25326001);
    shared.ensure(5000020);
    assert(f.fact(5000020) == M(0));
    M::set_mod(998244353);
    assert(f.max_n() == 0);
    assert(shared.C(30, 15).value() == 155117520);
    assert(other.max_n() == 10 && other.fact(10).value() == 10);
}

int main() {
    check_dynamic_mod();
    check_periodic_inverses();
    check_large_extensions();
    check_small_extensions();
    Factorial<modint<5000011>> near_mod(5000010);
    check_prime_tables(near_mod);
    check_combinations(near_mod);
    check_prime_past_mod<17>(8, 5000008);
    check_composite<1000000008>(0, 5000000);
    check_composite<25326001>(0, 5000000);
}
