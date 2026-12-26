#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_INTEGER_CONVOLUTION_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_INTEGER_CONVOLUTION_CPP

#include "bounded_convolution.cpp"

#ifndef FIRIEXP_LIBRARY_ARBITRARY_CONVOLUTION_U64_NAIVE_THRESHOLD
#define FIRIEXP_LIBRARY_ARBITRARY_CONVOLUTION_U64_NAIVE_THRESHOLD 8192
#endif

#ifndef FIRIEXP_LIBRARY_ARBITRARY_SQUARE_U64_NAIVE_THRESHOLD
#define FIRIEXP_LIBRARY_ARBITRARY_SQUARE_U64_NAIVE_THRESHOLD 32768
#endif

namespace ArbitraryConvolution {
    using NTT1 = NTT<167772161, 3>;
    using NTT2 = NTT<469762049, 3>;
    using NTT3 = NTT<754974721, 11>;

    namespace internal {
        static constexpr int CONVOLUTION_U64_NAIVE_THRESHOLD = FIRIEXP_LIBRARY_ARBITRARY_CONVOLUTION_U64_NAIVE_THRESHOLD;
        static constexpr int SQUARE_U64_NAIVE_THRESHOLD = FIRIEXP_LIBRARY_ARBITRARY_SQUARE_U64_NAIVE_THRESHOLD;

        constexpr NTT1 ntt1() { return {}; }
        constexpr NTT2 ntt2() { return {}; }
        constexpr NTT3 ntt3() { return {}; }

        static constexpr unsigned long long m1 = NTT1::MODV;
        static constexpr unsigned long long m2 = NTT2::MODV;
        static constexpr unsigned long long m3 = NTT3::MODV;
        static constexpr unsigned long long m12 = m1 * m2;

        template<unsigned long long Step, class T = unsigned long long>
        inline T combine(unsigned x1, unsigned x2, unsigned x3) {
            static const auto inv1 = StaticModInt<m2>(m1).inv().val;
            static const auto inv12 = StaticModInt<m3>(m12 % m3).inv().val;
            unsigned long long t = (x2 + m2 - x1) * inv1 % m2;
            unsigned long long x12 = x1 + m1 * t;
            unsigned long long u = (x3 + m3 - x12 % m3) * inv12 % m3;
            return x12 + T(Step) * u;
        }

        inline unsigned long long combine_u64(unsigned x1, unsigned x2, unsigned x3) {
            return combine<m12>(x1, x2, x3);
        }

        template<unsigned int TARGET_MOD>
        inline unsigned int combine_mod(unsigned x1, unsigned x2, unsigned x3) {
            return combine<m12 % TARGET_MOD>(x1, x2, x3) % TARGET_MOD;
        }
    }  // namespace internal

    inline vector<long long> convolution_i64(const vector<int> &a, const vector<int> &b) {
        if (a.empty() || b.empty()) return {};
        size_t n = a.size() + b.size() - 1;
        assert(n <= (1 << 24));
        if (a.size() * b.size() <= internal::CONVOLUTION_U64_NAIVE_THRESHOLD) {
            vector<__int128> sums(n);
            for (size_t i = 0; i < a.size(); ++i) {
                for (size_t j = 0; j < b.size(); ++j) {
                    sums[i + j] += (long long)a[i] * b[j];
                }
            }
            return vector<long long>(sums.begin(), sums.end());
        }

        auto c1 = internal::ntt1().convolution(a, b);
        auto c2 = internal::ntt2().convolution(a, b);
        auto c3 = internal::ntt3().convolution(a, b);
        constexpr __int128 product = (__int128)internal::m12 * internal::m3;
        vector<long long> res(n);
        for (size_t i = 0; i < n; ++i) {
            auto x = internal::combine<internal::m12, __int128>(c1[i], c2[i], c3[i]);
            res[i] = x > product / 2 ? x - product : x;
        }
        return res;
    }

    inline vector<unsigned long long> convolution_u64(const vector<unsigned int> &a, const vector<unsigned int> &b) {
        if (a.empty() || b.empty()) return {};
        if (1LL * (int)a.size() * (int)b.size() <= internal::CONVOLUTION_U64_NAIVE_THRESHOLD) {
            vector<unsigned long long> res(a.size() + b.size() - 1);
            for (int i = 0; i < (int)a.size(); ++i) {
                for (int j = 0; j < (int)b.size(); ++j) {
                    res[i + j] += (unsigned long long)a[i] * b[j];
                }
            }
            return res;
        }

        auto c1 = internal::ntt1().convolution(a, b);
        auto c2 = internal::ntt2().convolution(a, b);
        auto c3 = internal::ntt3().convolution(a, b);
        vector<unsigned long long> res(c1.size());
        for (int i = 0; i < (int)res.size(); ++i) {
            res[i] = internal::combine_u64(c1[i], c2[i], c3[i]);
        }
        return res;
    }

    inline vector<unsigned long long> square_u64(const vector<unsigned int> &a) {
        if (a.empty()) return {};
        if (1LL * (int)a.size() * (int)a.size() <= internal::SQUARE_U64_NAIVE_THRESHOLD) {
            vector<unsigned long long> res(a.size() * 2 - 1);
            for (int i = 0; i < (int)a.size(); ++i) {
                res[i + i] += (unsigned long long)a[i] * a[i];
                for (int j = i + 1; j < (int)a.size(); ++j) {
                    res[i + j] += 2ULL * (unsigned long long)a[i] * a[j];
                }
            }
            return res;
        }

        auto c1 = internal::ntt1().square(a);
        auto c2 = internal::ntt2().square(a);
        auto c3 = internal::ntt3().square(a);
        vector<unsigned long long> res(c1.size());
        for (int i = 0; i < (int)res.size(); ++i) {
            res[i] = internal::combine_u64(c1[i], c2[i], c3[i]);
        }
        return res;
    }
}

/**
 * @brief 整数畳み込み(2/3 NTT)
 */

#endif
