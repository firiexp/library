#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_BOUNDED_CONVOLUTION_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_BOUNDED_CONVOLUTION_CPP

#include "../internal/ntt_radix4.cpp"

namespace ArbitraryConvolution {
template<unsigned M>
struct StaticModInt {
    using Self = StaticModInt;
    unsigned val = 0;
    StaticModInt() = default;
    template<class T>
    StaticModInt(T v) {
        long long x = (long long)(v % (long long)M);
        if (x < 0) x += M;
        val = (unsigned)x;
    }
    static Self raw(unsigned v) { Self x; x.val = v; return x; }
    Self& operator+=(Self b) {
        val += b.val;
        if (val >= M) val -= M;
        return *this;
    }
    Self& operator-=(Self b) {
        val -= b.val;
        if (val >= M) val += M;
        return *this;
    }
    Self& operator*=(Self b) {
        val = (unsigned)((unsigned long long)val * b.val % M);
        return *this;
    }
    Self pow(long long n) const {
        Self x = *this, r = 1;
        while (n) {
            if (n & 1) r *= x;
            x *= x;
            n >>= 1;
        }
        return r;
    }
    Self inv() const { return pow(M - 2); }
    friend Self operator+(Self a, Self b) { return a += b; }
    friend Self operator-(Self a, Self b) { return a -= b; }
    friend Self operator*(Self a, Self b) { return a *= b; }
    friend bool operator==(Self a, Self b) { return a.val == b.val; }
    friend bool operator!=(Self a, Self b) { return a.val != b.val; }
};

template<unsigned MOD_, unsigned PRIMITIVE_ROOT_>
struct NTT : NttPlan<MOD_, PRIMITIVE_ROOT_, StaticModInt<MOD_>> {
    using mint = StaticModInt<MOD_>;
    static constexpr unsigned MODV = MOD_, G = PRIMITIVE_ROOT_;

    void ntt(vector<mint> &a, bool invert) const { this->transform(a, invert); }

private:
    template<bool Square, class T>
    vector<unsigned> product(const vector<T> &a, const vector<T> &b) const {
        if (a.empty() || b.empty()) return {};
        int need = (int)a.size() + (int)b.size() - 1, n = 1;
        while (n < need) n <<= 1;
        vector<mint> fa(n), fb(Square ? 0 : n);
        copy(a.begin(), a.end(), fa.begin());
        ntt(fa, false);
        if constexpr (Square) {
            for (auto &x : fa) x *= x;
        } else {
            copy(b.begin(), b.end(), fb.begin());
            ntt(fb, false);
            for (int i = 0; i < n; ++i) fa[i] *= fb[i];
        }
        ntt(fa, true);
        mint iz = this->inv_size(n);
        vector<unsigned> res(need);
        for (int i = 0; i < need; ++i) res[i] = (fa[i] * iz).val;
        return res;
    }

public:
    template<class T>
    vector<unsigned> convolution(const vector<T> &a, const vector<T> &b) const { return product<false>(a, b); }
    vector<unsigned> square(const vector<unsigned> &a) const { return product<true>(a, a); }
};
}

namespace BoundedConvolution {
using u64 = unsigned long long;
using NTT1 = ArbitraryConvolution::NTT<998244353, 3>;
using NTT2 = ArbitraryConvolution::NTT<1004535809, 3>;

namespace internal {
    constexpr NTT1 ntt1() { return {}; }
    constexpr NTT2 ntt2() { return {}; }
    inline u64 combine_u64(unsigned x1, unsigned x2) {
        constexpr u64 m1 = NTT1::MODV, m2 = NTT2::MODV;
        static const auto inv = NTT2::mint(m1).inv().val;
        return x1 + m1 * ((x2 + m2 - x1) * inv % m2);
    }

    inline vector<u64> combine(const vector<unsigned> &a, const vector<unsigned> &b) {
        vector<u64> res(a.size());
        for (size_t i = 0; i < a.size(); ++i) res[i] = combine_u64(a[i], b[i]);
        return res;
    }
}

inline vector<u64> convolution_u64(const vector<unsigned> &a, const vector<unsigned> &b) {
    return internal::combine(NTT1{}.convolution(a, b), NTT2{}.convolution(a, b));
}

inline vector<u64> square_u64(const vector<unsigned> &a) {
    return internal::combine(NTT1{}.square(a), NTT2{}.square(a));
}
}

#endif

/**
 * @brief 上限付き整数畳み込み（2 素数 NTT）
 */
