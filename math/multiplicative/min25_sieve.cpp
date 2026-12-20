#ifndef FIRIEXP_LIBRARY_MATH_MULTIPLICATIVE_MIN25_SIEVE_CPP
#define FIRIEXP_LIBRARY_MATH_MULTIPLICATIVE_MIN25_SIEVE_CPP

#include "../prime/linear_sieve.cpp"

template<class T>
class Min25Sieve {
    long long n;
    int root;
    vector<int> primes;
    vector<long long> values;

    template<class Update>
    void for_quotients(int p, Update update) const {
        size_t size = values.size();
        int large = size - root - 1;
        long long q = n / p;
        int last = min<long long>(large, q / p);
        int d = 1;
        for (; d <= large / p; ++d) update(size - d, size - d + 1, size - d * p);
        int j = q / d;
        while (d <= last && d <= j) {
            update(size - d, size - d + 1, j);
            ++d;
            j = q / d;
        }
        while (d <= last) {
            int end = min<long long>(last, q / j);
            update(size - end, size - d + 1, j);
            d = end + 1;
            --j;
        }
        int end = root + 1;
        for (j = root / p; j >= p; --j) {
            update(j * p, end, j);
            end = j * p;
        }
    }

public:
    explicit Min25Sieve(long long n) : n(n) {
        assert(0 <= n && n < 1LL * INT_MAX * INT_MAX);
        root = sqrtl(n);
        while (1LL * root * root > n) --root;
        while ((root + 1LL) * (root + 1LL) <= n) ++root;
        primes = LinearSieve(root).primes;
        int large = n / (root + 1LL);
        values.reserve(size_t(root) + large + 1);
        for (int x = 0; x <= root; ++x) values.push_back(x);
        for (int i = large; i > 0; --i) values.push_back(n / i);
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
            for_quotients(p, [&](size_t l, size_t r, size_t j) {
                T diff = weight * (g[j] - before);
                for (size_t i = l; i < r; ++i) g[i] -= diff;
            });
        }
        return g;
    }

    template<class PrimePower>
    T sum(vector<T> g, PrimePower f) const {
        assert(g.size() == values.size());
        if (!n) return T(0);
        vector<T> powers;
        for (auto it = primes.rbegin(); it != primes.rend(); ++it) {
            int p = *it;
            powers.clear();
            for (long long x = n; x >= p; x /= p) {
                powers.push_back(f(p, int(powers.size()) + 1));
            }
            T before = g[p];
            for_quotients(p, [&](size_t l, size_t r, size_t j) {
                for (int e = 1; ; ++e) {
                    T diff = powers[e - 1] * (g[j] - before) + powers[e];
                    for (size_t i = l; i < r; ++i) g[i] += diff;
                    if (values[j] < 1LL * p * p) break;
                    j = index(values[j] / p);
                }
            });
        }
        return g.back() + T(1);
    }
};

#endif

/**
 * @brief 乗法的関数の総和(Min_25 篩)
 */
