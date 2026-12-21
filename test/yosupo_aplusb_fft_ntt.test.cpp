#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned int;
using ull = unsigned long long;
constexpr int MOD = 998244353;

#include "../fps/core/fft.cpp"
#include "../fps/core/ntt.cpp"

template<class P>
void check_quotients() {
    static_assert(is_same_v<decltype(declval<P&>().cut(1)), P&>);
    static_assert(is_same_v<decltype(P().cut(1)), P>);
    P empty;
    assert(empty.exp().size() == 0 && empty.pow(0, 0).size() == 0);
    assert(empty.exp(3).v == vector<mint>({1, 0, 0}));
    assert((empty + 3).v == vector<mint>{3});
    P a(vector<mint>{2, 1, 0});
    a.shrink();
    assert(a.size() == 2 && a.eval(3) == mint(5));
    assert((a + 3 - 2).v == vector<mint>({3, 1}));
    assert((2 * a).v == (a * 2).v && (-a + a).v == vector<mint>(2));
    a *= 2;
    a -= 1;
    assert(a.v == vector<mint>({3, 2}));
    assert(P(a).cut(1).v == vector<mint>{3});
    auto &ref = a.cut(0);
    assert(&ref == &a && a.size() == 0);
    P f(vector<mint>{1, 2, 3, 4}), g(vector<mint>{1, 1});
    auto [q, r] = f.divmod(g);
    assert((q.v == vector<mint>{3, -1, 4}));
    assert(r.v == vector<mint>{-2});
    assert(((f.pre(4) * g.inv(4)).pre(4).v == vector<mint>{1, 1, 2, 2}));
}

void check_garner() {
    namespace A = ArbitraryConvolution;
    constexpr unsigned mod = 1U << 31;
    using Wide = __uint128_t;
    constexpr Wide bound = Wide(1 << 23) * (mod - 1) * (mod - 1);
    constexpr Wide product = Wide(A::NTT1::MODV) * A::NTT2::MODV * A::NTT3::MODV;
    static_assert(bound < product);
    for (Wide x : {Wide(0), Wide(1), Wide(ULLONG_MAX), bound, product - 1}) {
        unsigned a = x % A::NTT1::MODV, b = x % A::NTT2::MODV, c = x % A::NTT3::MODV;
        assert(A::internal::combine_mod<mod>(a, b, c) == x % mod);
        assert(A::internal::combine_mod<1>(a, b, c) == 0);
        if (x <= ULLONG_MAX) assert(A::internal::combine_u64(a, b, c) == x);
    }
}

int main() {
    check_garner();
    check_quotients<ArbitraryModPoly>();
    check_quotients<poly>();
    mt19937 rng(998);
    for (int n : {1, 2, 31, 67, 128, 129, 259, 513}) {
        ArbitraryModPoly f(n);
        for (auto &x : f.v) x = rng() % MOD;
        poly g(f.v);
        for (int deg : {0, 1, n / 2, n, n + 1}) {
            assert(f.pre(deg).v == g.pre(deg).v);
            assert(f.rev(deg).v == g.rev(deg).v);
            f[0] = g[0] = 3;
            assert(f.inv(deg).v == g.inv(deg).v);
            f[0] = g[0] = 1;
            assert(f.log(deg).v == g.log(deg).v);
            f[0] = g[0] = 0;
            assert(f.exp(deg).v == g.exp(deg).v);
            for (long long k : {0LL, 1LL, 3LL, 65LL, LLONG_MAX}) {
                assert(f.pow(k, deg).v == g.pow(k, deg).v);
            }
            f[0] = g[0] = 2;
            assert(f.pow(LLONG_MAX, deg).v == g.pow(LLONG_MAX, deg).v);
        }
        assert(f.diff().v == g.diff().v);
        assert(f.integral().v == g.integral().v);
        ArbitraryModPoly divisor(n / 2 + 2);
        for (int i = 0; i + 1 < divisor.size(); ++i) divisor[i] = 1 + rng() % (MOD - 1);
        poly fixed_divisor(divisor.v);
        auto [q, r] = f.divmod(divisor);
        auto [fixed_q, fixed_r] = g.divmod(fixed_divisor);
        assert(q.v == fixed_q.v && r.v == fixed_r.v);
        assert(f.mod(divisor).v == g.mod(fixed_divisor).v);
    }
}
