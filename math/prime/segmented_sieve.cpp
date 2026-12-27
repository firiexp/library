#ifndef FIRIEXP_LIBRARY_MATH_PRIME_SEGMENTED_SIEVE_CPP
#define FIRIEXP_LIBRARY_MATH_PRIME_SEGMENTED_SIEVE_CPP

#include "get_prime.cpp"

namespace segmented_sieve_detail {
inline bool valid(long long l, long long r) {
    using U = unsigned long long;
    constexpr U bound = U(numeric_limits<int>::max()) + 1;
    return 0 <= l && l <= r && (r == 0 || U(r - 1) / bound < bound);
}

inline int limit(long long r) {
    using U = unsigned long long;
    U top = r ? r - 1 : 0;
    U k = U(std::sqrt(double(top)));
    while (k * k > top) --k;
    while ((k + 1) * (k + 1) <= top) ++k;
    return int(k);
}

inline long long first(long long l, long long p) {
    return max(p * p, (l + p - 1) / p * p);
}

template<int A, int B, int C = 1>
struct Filter {
    static constexpr int period = A * B * C;
    static_assert(period >= 64);
    unsigned long long mask[period]{};
    constexpr Filter() {
        for (int j = 0; j < period; ++j) {
            for (int i = 0; i < 64; ++i) {
                int x = 2 * (j + i) + 1;
                if (x % A && x % B && (C == 1 || x % C)) mask[j] |= 1ULL << i;
            }
        }
    }
    unsigned long long take(int &offset) const {
        auto v = mask[offset];
        if ((offset += 64) >= period) offset -= period;
        return v;
    }
};

inline vector<long long> enumerate(long long l, long long r) {
    vector<long long> primes;
    if (r - l >= 1024) primes.reserve(size_t((r - l) / (std::log(double(r)) - 1.5)));
    static constexpr int small[] = {2, 3, 5, 7, 11, 13};
    for (int p : small) if (l <= p && p < r) primes.push_back(p);
    l = max(l, 15LL) | 1;
    if (l >= r) return primes;
    int root = limit(r);
    vector<int> base = get_prime(root);
    using U = unsigned long long;
    long long block = max(1 << 17, root);
    vector<U> bits((min(block, (r - l + 1) / 2) + 63) / 64);
    for (; l < r; l += 2 * block) {
        long long len = min(block, (r - l + 1) / 2);
        size_t words = (len + 63) / 64;
        static constexpr Filter<3, 5, 7> a;
        static constexpr Filter<11, 13> b;
        int i1 = int(l / 2 % a.period), i2 = int(l / 2 % b.period);
        for (size_t i = 0; i < words; ++i) bits[i] = a.take(i1) & b.take(i2);
        for (size_t j = std::size(small); j < base.size(); ++j) {
            long long p = base[j];
            if (p * p >= l + 2 * len) break;
            long long d = p * p - l;
            if (d < 0) {
                d = p - 1 - (l - 1) % p;
                if (d & 1) d += p;
            }
            for (long long i = d / 2; i < len; i += p)
                bits[i >> 6] &= ~(U(1) << (i & 63));
        }
        if (len & 63) bits[words - 1] &= (U(1) << (len & 63)) - 1;
        for (size_t i = 0; i < words; ++i) {
            U x = bits[i];
            while (x) {
                primes.push_back(l + 128 * static_cast<long long>(i) + 2 * __builtin_ctzll(x));
                x &= x - 1;
            }
        }
    }
    return primes;
}

inline vector<vector<long long>> decompose(long long l, long long r) {
    vector<vector<long long>> factors(r - l);
    int root = limit(r);
    auto base = get_prime(root);
    long long block = max(8192, root / 8);
    vector<long long> remaining(min(block, r - l));
    for (long long begin = l; begin < r; begin += block) {
        long long end = min(r, begin + block);
        iota(remaining.begin(), remaining.begin() + (end - begin), begin);
        for (long long p : base) {
            if (p * p >= end) break;
            for (long long x = first(begin, p); x < end; x += p) {
                auto &out = factors[x - l];
                if (out.empty()) out.reserve(5);
                auto &v = remaining[x - begin];
                do {
                    out.push_back(p);
                    v /= p;
                } while (v % p == 0);
            }
        }
        for (long long x = begin; x < end; ++x) {
            long long v = remaining[x - begin];
            if (v > 1) factors[x - l].push_back(v);
        }
    }
    return factors;
}

}

inline vector<long long> segmented_primes(long long l, long long r) {
    assert(segmented_sieve_detail::valid(l, r));
    if (l == r || r <= 2) return {};
    return segmented_sieve_detail::enumerate(l, r);
}

inline vector<vector<long long>> segmented_prime_factors(long long l, long long r) {
    assert(segmented_sieve_detail::valid(l, r));
    if (l == r || r <= 2) return vector<vector<long long>>(r - l);
    return segmented_sieve_detail::decompose(l, r);
}

#endif

/**
 * @brief 区間篩による素数列挙と素因数分解
 */
