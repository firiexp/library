#ifndef FIRIEXP_LIBRARY_MATH_MULTIPLICATIVE_MIN25_SIEVE_CPP
#define FIRIEXP_LIBRARY_MATH_MULTIPLICATIVE_MIN25_SIEVE_CPP

#include "../prime/linear_sieve.cpp"

template<class T>
class Min25Sieve {
    long long n;
    int root;
    vector<int> primes;
    vector<long long> values;

public:
    explicit Min25Sieve(long long n) : n(n) {
        assert(0 <= n && n < 1LL * INT_MAX * INT_MAX);
        root = sqrtl(n);
        while (1LL * root * root > n) --root;
        while ((root + 1LL) * (root + 1LL) <= n) ++root;
        primes = LinearSieve(root).primes;
        for (int x = 0; x <= root; ++x) values.push_back(x);
        for (int i = n / (root + 1LL); i > 0; --i) values.push_back(n / i);
    }

    size_t index(long long x) const {
        assert(0 <= x && x <= n && (x <= root || n / (n / x) == x));
        return x <= root ? size_t(x) : values.size() - n / x;
    }

    template<class Prefix>
    vector<T> prime_sum(Prefix prefix) const {
        vector<T> g(values.size(), T(0));
        for (size_t i = 1; i < g.size(); ++i) g[i] = prefix(values[i]) - T(1);
        for (int p : primes) {
            T before = g[p - 1], weight = g[p] - before;
            for (size_t i = g.size() - 1; values[i] >= 1LL * p * p; --i) {
                g[i] -= weight * (g[index(values[i] / p)] - before);
            }
        }
        return g;
    }

    template<class PrimePower>
    T sum(vector<T> g, PrimePower f) const {
        assert(g.size() == values.size());
        if (!n) return T(0);
        for (auto it = primes.rbegin(); it != primes.rend(); ++it) {
            int p = *it;
            vector<T> powers;
            for (long long x = n; x >= p; x /= p) {
                powers.push_back(f(p, int(powers.size()) + 1));
            }
            for (size_t i = g.size() - 1; values[i] >= 1LL * p * p; --i) {
                long long x = values[i] / p;
                for (int e = 1; x >= p; ++e, x /= p) {
                    g[i] += powers[e - 1] * (g[index(x)] - g[p]) + powers[e];
                }
            }
        }
        return g.back() + T(1);
    }
};

#endif

/**
 * @brief 乗法的関数の総和(Min_25 篩)
 */
