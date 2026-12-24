#ifndef FIRIEXP_LIBRARY_MATH_MULTIPLICATIVE_TOTIENT_MOBIUS_SUM_CPP
#define FIRIEXP_LIBRARY_MATH_MULTIPLICATIVE_TOTIENT_MOBIUS_SUM_CPP

class TotientMobiusSum {
    long long n;
    vector<long long> prefix_phi;
    vector<int> prefix_mobius;
    vector<__int128> large_phi;
    vector<long long> large_mobius;

    static int floor_root(long long x) {
        long long root = sqrtl(x);
        while (root * root > x) --root;
        while ((root + 1) * (root + 1) <= x) ++root;
        return int(root);
    }

    static int default_limit(long long n) {
        assert(0 <= n && n < 1LL * INT_MAX * INT_MAX);
        long long root = floor_root(n);
        long long balanced = powl(n, 2.0L / 3);
        return max(root, min(balanced, 1000000LL));
    }

    void sieve_odd(int limit) {
        prefix_phi.assign(limit + 1, 0);
        prefix_mobius.assign(limit + 1, 0);
        if (limit == 0) return;
        prefix_phi[1] = prefix_mobius[1] = 1;
        vector<int> primes;
        for (int k = 2; k <= (limit + 1) / 2; ++k) {
            int d = 2 * k - 1;
            if (prefix_phi[k] == 0) {
                primes.push_back(d);
                prefix_phi[k] = d - 1;
                prefix_mobius[k] = -1;
            }
            for (int p : primes) {
                long long x = 1LL * d * p;
                if (x > limit) break;
                int j = (x + 1) / 2;
                if (d % p == 0) {
                    prefix_phi[j] = prefix_phi[k] * p;
                    prefix_mobius[j] = 0;
                    break;
                }
                prefix_phi[j] = prefix_phi[k] * (p - 1);
                prefix_mobius[j] = -prefix_mobius[k];
            }
            prefix_phi[k] += prefix_phi[k - 1];
            prefix_mobius[k] += prefix_mobius[k - 1];
        }
    }

    template<bool Fits32>
    void build_odd(int i, long long x, int limit, const vector<uint64_t>& inv) {
        assert(!Fits32 || x <= UINT32_MAX);
        using Int = conditional_t<Fits32, long long, __int128>;
        int root = floor_root(x);
        int large_end = x / (limit + 1);
        long long half = (x + 1) / 2;
        int odd_root = (root + 1) / 2;
        Int phi = Int(half) * half - (half - odd_root);
        Int mobius = 1 - (half - odd_root);
        for (int k = 2; k <= odd_root; ++k) {
            int d = 2 * k - 1;
            long long q = (__uint128_t(x) * inv[k]) >> 64;
            if constexpr (!Fits32) q -= q * d > x;
            long long terms = (q + 1) / 2 - odd_root;
            phi -= (prefix_phi[k] - prefix_phi[k - 1]) * terms;
            mobius -= (prefix_mobius[k] - prefix_mobius[k - 1]) * terms;
            if (d <= large_end) {
                long long j = 1LL * i * d;
                phi -= Int(large_phi[j]);
                mobius -= large_mobius[j];
            } else {
                phi -= prefix_phi[(q + 1) / 2];
                mobius -= prefix_mobius[(q + 1) / 2];
            }
        }
        large_phi[i] = phi;
        large_mobius[i] = mobius;
    }

    void restore_even(int limit, int count) {
        for (int i = 1; i <= count; ++i) {
            if (2LL * i <= count) {
                large_phi[i] -= large_phi[2 * i];
                large_mobius[i] -= large_mobius[2 * i];
            } else {
                int k = (n / (2LL * i) + 1) / 2;
                large_phi[i] -= prefix_phi[k];
                large_mobius[i] -= prefix_mobius[k];
            }
        }
        for (int i = limit; i >= 1; --i) {
            int k = (i + 1) / 2, h = (i / 2 + 1) / 2;
            prefix_phi[i] = prefix_phi[k] - prefix_phi[h];
            prefix_mobius[i] = prefix_mobius[k] - prefix_mobius[h];
        }
        for (int i = 1; i <= limit; ++i) prefix_phi[i] += 2 * prefix_phi[i / 2];
        for (int i = count; i >= 1; --i) {
            if (2LL * i <= count) large_phi[i] += 2 * large_phi[2 * i];
            else large_phi[i] += 2 * prefix_phi[n / (2LL * i)];
        }
    }

public:
    explicit TotientMobiusSum(long long n) : TotientMobiusSum(n, default_limit(n)) {}

    TotientMobiusSum(long long n, int limit) : n(n) {
        assert(0 <= n && 0 <= limit && limit <= n && limit < INT_MAX);
        assert(n / (limit + 1LL) <= limit);
        sieve_odd(limit);
        int count = n / (limit + 1LL);
        large_phi.resize(count + 1);
        large_mobius.resize(count + 1);
        int odd_root = (floor_root(n) + 1) / 2;
        vector<uint64_t> inv(odd_root + 1);
        for (int k = 2; k <= odd_root; ++k) inv[k] = UINT64_MAX / (2 * k - 1) + 1;
        for (int i = count; i >= 1; --i) {
            long long x = n / i;
            if (x <= UINT32_MAX) build_odd<true>(i, x, limit, inv);
            else build_odd<false>(i, x, limit, inv);
        }
        restore_even(limit, count);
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
        return {large_phi[i], large_mobius[i]};
    }
};

#endif

/**
 * @brief オイラーのφ関数とメビウス関数の総和
 */
