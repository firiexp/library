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

    template<bool Square, bool Normalize = true, class T>
    vector<unsigned> product(const vector<T> &a, const vector<T> &b, int need = 0) const {
        if (a.empty() || b.empty()) return {};
        if (!need) need = (int)a.size() + (int)b.size() - 1;
        int n = 1;
        while (n < need) n <<= 1;
        assert(a.size() <= size_t(n) && b.size() <= size_t(n));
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
        for (int i = 0; i < need; ++i) res[i] = Normalize ? (fa[i] * iz).val : fa[i].val;
        return res;
    }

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
    inline constexpr NTT1 ntt1() { return {}; }
    inline constexpr NTT2 ntt2() { return {}; }
    inline constexpr u64 m1 = NTT1::MODV, m2 = NTT2::MODV;

    using Values = vector<unsigned>;
    inline vector<u64> direct(const Values &a, const Values &b) {
        vector<u64> result(a.size() + b.size() - 1);
        for (size_t i = 0; i < a.size(); ++i) if (a[i]) {
            for (size_t j = 0; j < b.size(); ++j) result[i + j] += u64(a[i]) * b[j];
        }
        return result;
    }

    struct Bounds {
        u64 sum = 0;
        unsigned high = 0, count = 0;
        explicit Bounds(const Values &a) {
            for (auto x : a) {
                sum += x;
                high = max(high, x);
                count += x != 0;
            }
        }
    };

    template<bool Square, class Transform>
    inline vector<unsigned> residues(const Values &a, const Values &b, int n, bool split, Transform ntt) {
        if (!split) {
            return ntt.template product<Square, Transform::MODV == m1>(a, b, n);
        }
        int m = (int)a.size(), width = 1;
        while (width < m * 4) width *= 2;
        using Mint = typename Transform::mint;
        vector<Mint> fixed(width), block(width);
        copy(a.begin(), a.end(), fixed.begin());
        ntt.ntt(fixed, false);
        auto scale = ntt.inv_size(width);
        for (auto &v : fixed) v *= scale;
        vector<unsigned> out(n);
        int step = width - m + 1;
        for (int i = 0; i < (int)b.size(); i += step) {
            int len = min(step, int(b.size()) - i);
            copy_n(b.begin() + i, len, block.begin());
            fill(block.begin() + len, block.end(), Mint{});
            ntt.ntt(block, false);
            for (int j = 0; j < width; ++j) block[j] *= fixed[j];
            ntt.ntt(block, true);
            for (int j = 0; j < len + m - 1; ++j) out[i + j] = (Mint::raw(out[i + j]) + block[j]).val;
        }
        return out;
    }

    template<bool Square>
    inline vector<u64> product(const Values &a, const Values &b) {
        if (a.empty() || b.empty()) return {};
        int need = (int)(a.size() + b.size() - 1);
        assert(a.size() + b.size() <= (1 << 21) + 1);
        if (a.size() > b.size()) return product<Square>(b, a);
        if (a.size() <= 32 || u64(a.size()) * b.size() <= 16384) return direct(a, b);
        Bounds x(a), y = Square ? x : Bounds(b);
        if (!x.high || !y.high) return vector<u64>(need);
        if (x.count <= 16 && size_t(y.count) * 4 >= b.size()) return direct(a, b);
        if (y.count <= 16 && size_t(x.count) * 4 >= a.size()) return direct(b, a);
        if (u64(x.count) * y.count <= 16ULL * need) {
            const auto &p = x.count < y.count ? a : b;
            const auto &q = x.count < y.count ? b : a;
            vector<pair<int, unsigned>> nz;
            nz.reserve(min(x.count, y.count));
            for (int j = 0; j < (int)p.size(); ++j) if (p[j]) nz.emplace_back(j, p[j]);
            vector<u64> result(need);
            for (int i = 0; i < (int)q.size(); ++i) if (q[i]) {
                for (auto [j, value] : nz) result[i + j] += u64(q[i]) * value;
            }
            return result;
        }
        int length = 1;
        while (length < need) length *= 2;
        int half = length / 2, excess = need - half;
        if (b.size() <= size_t(half) && u64(excess) * excess <= 16ULL * need) length = half;
        bool split = a.size() * 16 <= b.size() && length >= need;
        int n = min(length, need);
        auto u = residues<Square>(a, b, n, split, ntt1());
        vector<u64> result;
        if (x.sum <= (m1 - 1) / y.high || y.sum <= (m1 - 1) / x.high) {
            result.reserve(need);
            result.assign(u.begin(), u.end());
            result.resize(need);
        } else {
            auto v = residues<Square>(a, b, n, split, ntt2());
            constexpr u64 inv = NTT2::Roots::power(m1, m2 - 2);
            u64 scale = split ? inv : ntt2().inv_size(length).val * inv % m2;
            result.resize(need);
            for (int i = 0; i < n; ++i) result[i] = u[i] + m1 * ((v[i] * scale + (m2 - u[i]) * inv) % m2);
        }
        for (int i = 0; i < need - n; ++i) {
            u64 tail = 0;
            for (int j = 0; j <= i; ++j) tail += u64(a[a.size() - 1 - j]) * b[b.size() - 1 - i + j];
            int k = need - 1 - i;
            result[k] = tail;
            if (result[k - n] < tail) result[k - n] += m1 * m2;
            result[k - n] -= tail;
        }
        return result;
    }
}

inline vector<u64> convolution_u64(const vector<unsigned> &a, const vector<unsigned> &b) {
    return internal::product<false>(a, b);
}

inline vector<u64> square_u64(const vector<unsigned> &a) {
    return internal::product<true>(a, a);
}
}

#endif

/**
 * @brief 上限付き整数畳み込み（2 素数 NTT）
 */
