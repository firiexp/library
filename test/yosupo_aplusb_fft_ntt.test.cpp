#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned int;
using ull = unsigned long long;
inline constexpr int MOD = 998244353;

#include "../fps/core/fft.cpp"
#include "../fps/core/ntt.cpp"
#include "../math/convolution/bounded_convolution.cpp"

template<class P>
inline void check_quotients() {
    static_assert(is_same_v<decltype(declval<P&>().cut(1)), P&>);
    static_assert(is_same_v<decltype(P().cut(1)), P>);
    P empty;
    assert(empty.exp().size() == 0 && empty.pow(0, 0).size() == 0);
    assert(empty.exp(3).v == vector<mint>({1, 0, 0}));
    const vector<mint> constant{mint(3)};
    assert((empty + 3).v == constant);
    P a(vector<mint>{2, 1, 0});
    a.shrink();
    assert(a.size() == 2 && a.eval(3) == mint(5));
    assert((a + 3 - 2).v == vector<mint>({3, 1}));
    assert((2 * a).v == (a * 2).v && (-a + a).v == vector<mint>(2));
    a *= 2;
    a -= 1;
    assert(a.v == vector<mint>({3, 2}));
    assert(P(a).cut(1).v == constant);
    auto &ref = a.cut(0);
    assert(&ref == &a && a.size() == 0);
    P f(vector<mint>{1, 2, 3, 4}), g(vector<mint>{1, 1});
    auto [q, r] = f.divmod(g);
    assert((q.v == vector<mint>{3, -1, 4}));
    assert(r.v == vector<mint>{mint(-2)});
    assert(((f.pre(4) * g.inv(4)).pre(4).v == vector<mint>{1, 1, 2, 2}));
}

inline void check_garner() {
    namespace D = ArbitraryConvolution::mod_detail;
#ifdef __SIZEOF_INT128__
    constexpr unsigned mod = 1U << 31;
    using Wide = unsigned __int128;
    constexpr int base = min({D::A::max_base, D::B::max_base, D::C::max_base});
    constexpr Wide bound = (Wide(1) << (base - 1)) * (mod - 1) * (mod - 1);
    constexpr Wide product = Wide(D::p) * D::q * D::r;
    static_assert(bound < product);
    const Wide values[] = {0, 1, D::p - 1, D::p, D::p * D::q - 1, D::p * D::q,
                           numeric_limits<ull>::max(), bound, product - 1};
#else
    using Wide = ull;
    const Wide values[] = {0, 1, numeric_limits<ull>::max()};
#endif
    for (Wide x : values) {
        ull a = x % D::p, b = x % D::q, c = x % D::r;
        for (int n : {1, 512, 1 << 24}) {
            D::Restore crt(n);
            ull i = a * n % D::p, j = b * n % D::q, k = c * n % D::r;
            assert(crt.get<3>(i, j, k) == x % MOD);
            if (x < D::p * D::q) assert(crt.get<2>(i, j) == x % MOD);
            if (x < D::p) assert(crt.get<1>(i) == x % MOD);
        }
    }
}

template<unsigned M, unsigned G, class T>
inline void check_transform(const NttPlan<M, G, T>& plan, mt19937& rng) {
    for (int h = 0; h <= 30; ++h) assert(plan.inv_size(1 << h) * T(1 << h) == T(1));
    for (int h = 0; h <= min(10, plan.max_base); ++h) {
        int n = 1 << h;
        vector<T> a(n);
        for (auto& x : a) x = rng();
        a[0] = M - 1;
        auto b = a;
        plan.transform(b, false);
        T root = T(G).pow((M - 1) / n), x = 1;
        for (int j = 0; j < n; ++j) {
            int k = 0;
            for (int i = 0; i < h; ++i) k = 2 * k + ((j >> i) & 1);
            T y = 0;
            for (int i = n - 1; i >= 0; --i) y = y * x + a[i];
            assert(b[k] == y);
            x *= root;
        }
        plan.transform(b, true);
        for (int i = 0; i < n; ++i) assert(b[i] == a[i] * T(n));
    }
}

inline void check_blocks(mt19937 &rng) {
    for (int h : {11, 12, 13, 14, 17, 18}) {
        int n = 1 << h;
        vector<mint> a(n);
        for (auto &x : a) x = rng();
        auto b = a;
        ntt.transform(b, false);
        for (int j : {0, 1, n / 2, n - 1, int(rng() % n)}) {
            int k = 0;
            for (int bit = 0; bit < h; ++bit) k = k * 2 + ((j >> bit) & 1);
            mint x = mint(ntt_root).pow((ntt_mod - 1) / n * j), y = 0;
            for (int i = n - 1; i >= 0; --i) y = y * x + a[i];
            assert(b[k] == y);
        }
        ntt_ifft(b);
        assert(b == a);
    }
}

struct TaggedResidue {
    unsigned short val, tag;
    static TaggedResidue raw(unsigned x) { return {static_cast<unsigned short>(x), 77}; }
};

struct BitFieldResidue {
    unsigned val : 16;
    unsigned tag : 16;
    static BitFieldResidue raw(unsigned x) { return {x, 77}; }
};

template<class T>
inline void check_layout() {
    NttPlan<257, 3, T> plan;
    for (int n : {32, 64, 128, 256}) {
        vector<T> a(n, T::raw(0));
        a[0] = T::raw(1);
        plan.transform(a, false);
        for ([[maybe_unused]] auto x : a) assert(x.val == 1 && x.tag == 77);
        plan.transform(a, true);
        for (int i = 0; i < n; ++i) {
            assert(a[i].val == (i ? 0U : unsigned(n)) && a[i].tag == 77);
        }
    }
}

int main() {
    check_garner();
    check_layout<TaggedResidue>();
    check_layout<BitFieldResidue>();
    check_quotients<ArbitraryModPoly>();
    check_quotients<poly>();
    mt19937 transform_rng(696);
    check_transform(ntt, transform_rng);
    check_blocks(transform_rng);
    check_transform(ArbitraryConvolution::mod_detail::A{}, transform_rng);
    check_transform(ArbitraryConvolution::mod_detail::B{}, transform_rng);
    check_transform(ArbitraryConvolution::mod_detail::C{}, transform_rng);
    check_transform(ArbitraryConvolution::NTT<167772161, 3>(), transform_rng);
    check_transform(ArbitraryConvolution::NTT<469762049, 3>(), transform_rng);
    check_transform(ArbitraryConvolution::NTT<754974721, 11>(), transform_rng);
    check_transform(BoundedConvolution::internal::ntt2(), transform_rng);
    check_transform(ArbitraryConvolution::NTT<3, 2>(), transform_rng);
    check_transform(ArbitraryConvolution::NTT<17, 3>(), transform_rng);
    check_transform(ArbitraryConvolution::NTT<193, 5>(), transform_rng);
    check_transform(ArbitraryConvolution::NTT<2147483647, 7>(), transform_rng);
    check_transform(ArbitraryConvolution::NTT<1224736769, 3>(), transform_rng);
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
            for (long long k : {0LL, 1LL, 3LL, 65LL, numeric_limits<ll>::max()}) {
                assert(f.pow(k, deg).v == g.pow(k, deg).v);
            }
            f[0] = g[0] = 2;
            assert(f.pow(numeric_limits<ll>::max(), deg).v == g.pow(numeric_limits<ll>::max(), deg).v);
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
