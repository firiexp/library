#ifndef FIRIEXP_LIBRARY_MATH_MULTIPLICATIVE_TOTIENT_MOBIUS_SUM_CPP
#define FIRIEXP_LIBRARY_MATH_MULTIPLICATIVE_TOTIENT_MOBIUS_SUM_CPP

#include "../prime/linear_sieve.cpp"

class TotientMobiusSum {
    long long n;
    vector<long long> prefix_phi;
    vector<int> prefix_mobius;
    vector<pair<__int128, long long>> large;

    static int default_limit(long long n) {
        assert(0 <= n && n < 1LL * INT_MAX * INT_MAX);
        long long root = sqrtl(n);
        long long balanced = powl(n, 2.0L / 3);
        int limit = max(root, min(balanced, 1000000LL));
        if (n / (limit + 1LL) > limit) ++limit;
        return limit;
    }

    template<class UInt, class Phi>
    pair<__int128, long long> build_large(int i, UInt x, UInt limit) const {
        UInt large_end = x / (limit + 1);
        Phi phi = Phi(x / 2) * (Phi(x) + 1) + (x % 2 ? (Phi(x) + 1) / 2 : 0);
        uint64_t mobius = 1;
        for (UInt l = 2; l <= large_end; ++l) {
            const auto& value = large[uint64_t(i) * l];
            phi -= Phi(value.first);
            mobius -= uint64_t(value.second);
        }

        UInt l = max(UInt(2), large_end + 1);
        UInt q = x / l;
        while (q > l) {
            phi -= Phi(prefix_phi[q]);
            mobius -= uint64_t(prefix_mobius[q]);
            q = x / ++l;
        }
        while (q > 1) {
            UInt r = x / q;
            UInt length = r - l + 1;
            phi -= Phi(prefix_phi[q]) * length;
            mobius -= uint64_t(prefix_mobius[q]) * length;
            l = r + 1;
            --q;
        }
        phi -= x - l + 1;
        mobius -= x - l + 1;
        long long signed_mobius = mobius <= LLONG_MAX ? static_cast<long long>(mobius)
                                                     : -1 - static_cast<long long>(~mobius);
        return {phi, signed_mobius};
    }

public:
    explicit TotientMobiusSum(long long n) : TotientMobiusSum(n, default_limit(n)) {}

    TotientMobiusSum(long long n, int limit) : n(n) {
        assert(0 <= limit && limit <= n && limit < INT_MAX);
        assert(n / (limit + 1LL) <= limit);
        LinearSieve sieve(limit, false, true, true);
        prefix_phi.resize(limit + 1);
        prefix_mobius = std::move(sieve.mobius);
        for (int i = 1; i <= limit; ++i) {
            prefix_phi[i] = prefix_phi[i - 1] + sieve.phi[i];
            prefix_mobius[i] += prefix_mobius[i - 1];
        }

        int count = n / (limit + 1LL);
        large.resize(count + 1);
        for (int i = count; i >= 1; --i) {
            long long x = n / i;
            if (x <= UINT32_MAX) large[i] = build_large<uint32_t, uint64_t>(i, x, limit);
            else if (x <= 6000000000LL) large[i] = build_large<uint64_t, uint64_t>(i, x, limit);
            else large[i] = build_large<uint64_t, __int128>(i, x, limit);
        }
    }

    pair<long long, long long> get(long long x) const {
        auto [phi, mobius] = get_big(x);
        assert(phi <= LLONG_MAX);
        return {static_cast<long long>(phi), mobius};
    }

    pair<__int128, long long> get_big(long long x) const {
        assert(0 <= x && x <= n);
        if (x < (long long)prefix_phi.size()) return {prefix_phi[x], prefix_mobius[x]};
        long long i = n / x;
        assert(n / i == x);
        return large[i];
    }
};

#endif

/**
 * @brief オイラーのφ関数とメビウス関数の総和
 */
