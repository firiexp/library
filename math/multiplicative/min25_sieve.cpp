#ifndef FIRIEXP_LIBRARY_MATH_MULTIPLICATIVE_MIN25_SIEVE_CPP
#define FIRIEXP_LIBRARY_MATH_MULTIPLICATIVE_MIN25_SIEVE_CPP

namespace min25_detail {
template<class T>
inline constexpr unsigned firiexp_canonical_modulus(const T*) { return 0; }
}

template<class T>
class Min25Sieve {
    long long n;
    int root;
    vector<int> primes;
    vector<long long> quotient;

#if defined(__SIZEOF_INT128__)
    static constexpr bool wide = is_same_v<T, __int128_t> || is_same_v<T, __uint128_t>;
    using Unsigned = conditional_t<wide, __uint128_t, unsigned long long>;
#else
    static constexpr bool wide = false;
    using Unsigned = unsigned long long;
#endif
    static constexpr bool word = wide || (is_integral_v<T> && numeric_limits<T>::is_bounded &&
                                          sizeof(T) <= sizeof(Unsigned));
    using U = conditional_t<word, Unsigned, T>;

    static T value(U x) {
        if constexpr (word && numeric_limits<T>::is_signed) {
            constexpr U hi = numeric_limits<T>::max(), mask = 2 * hi + 1;
            x &= mask;
            if (x > hi) return T(-1 - T(mask - x));
        }
        return T(x);
    }

    size_t table_size() const { return quotient.size() + root; }

    void list_primes() {
        if (root < 2) return;
        primes.push_back(2);
        vector<int> least(root / 2 + 1);
        for (int i = 3; i <= root; i += 2) {
            if (!least[i / 2]) primes.push_back(i);
            for (size_t j = 1; j < primes.size(); ++j) {
                int p = primes[j];
                long long x = 1LL * p * i;
                if (x > root) break;
                least[x / 2] = p;
                if (least[i / 2] == p) break;
            }
        }
    }

    template<bool inverse>
    void transform(vector<T>& g, int p, T weight) const {
        using min25_detail::firiexp_canonical_modulus;
        constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T*>(nullptr));
        T before = g[p - 1];
#if defined(__SIZEOF_INT128__)
        uint64_t scale = 0;
        if constexpr (mod && mod <= (1U << 31)) {
            unsigned w = inverse ? weight.val : mod - weight.val;
            scale = uint64_t(((__uint128_t(w) << 64) + mod - 1) / mod);
        }
#endif
        for_quotients<inverse>(p, [&](size_t l, size_t r, size_t j) {
            if constexpr (mod && mod <= (1U << 31)) {
                unsigned x = g[j].val + (mod - before.val);
#if defined(__SIZEOF_INT128__)
                unsigned diff = __uint128_t(x * scale) * mod >> 64;
#else
                unsigned w = inverse ? weight.val : mod - weight.val;
                unsigned diff = x * 1ULL * w % mod;
#endif
                auto add = [&](T& a) {
                    unsigned y = a.val + diff;
                    a.val = min(y, y - mod);
                };
                for (; r - l >= 8; l += 8)
                    for (int i = 0; i < 8; ++i) add(g[l + i]);
                for (; l < r; ++l) add(g[l]);
            } else {
                U diff = U(weight) * (U(g[j]) - U(before));
                for (; l < r; ++l) {
                    if constexpr (inverse) g[l] = value(U(g[l]) + diff);
                    else g[l] = value(U(g[l]) - diff);
                }
            }
        });
    }

    template<bool inverse, class Update>
    void for_quotients(int p, Update update) const {
        size_t size = table_size();
        int large = int(quotient.size()) - 1;
        long long q = n / p;
        int last = min<long long>(large, q / p);
        int high = large / p;
        auto large_sources = [&] {
            if constexpr (inverse) {
                for (int d = high; d >= 1; --d) update(size - d, size - d + 1, size - d * p);
            } else {
                for (int d = 1; d <= high; ++d) update(size - d, size - d + 1, size - d * p);
            }
        };
        auto small_targets = [&] {
            if constexpr (inverse) {
                for (int j = p; j <= root / p; ++j)
                    update(j * p, j == root / p ? root + 1 : (j + 1) * p, j);
            } else {
                int end = root + 1;
                for (int j = root / p; j >= p; --j) {
                    update(j * p, end, j);
                    end = j * p;
                }
            }
        };
        if constexpr (inverse) small_targets();
        else large_sources();
        auto middle = [&](auto divide) {
            int d = high + 1;
            int low = min(last, max(p, int(quotient.back() / p)));
            for (; d <= low; ++d) update(size - d, size - d + 1, divide(d));
            int end = last;
            for (; d <= last; ++d) {
                int x = divide(d);
                if (x < d) {
                    update(size - end, size - d + 1, d - 1);
                    break;
                }
                update(size - d, size - d + 1, x);
                update(size - end, size - x, d - 1);
                end = x;
            }
        };
#if defined(__SIZEOF_INT128__)
        unsigned long long inv = ~0ULL / p + 1;
        if (inv > static_cast<unsigned long long>(n)) {
            middle([&](int i) { return int(__uint128_t(quotient[i]) * inv >> 64); });
        } else
#endif
            middle([&](int i) { return int(q / i); });
        if constexpr (inverse) large_sources();
        else small_targets();
    }

public:
    explicit Min25Sieve(long long n) : n(n) {
        assert(0 <= n && n < 1LL * INT_MAX * INT_MAX);
        root = sqrtl(n);
        while (1LL * root * root > n) --root;
        while ((root + 1LL) * (root + 1LL) <= n) ++root;
        list_primes();
        int large = n / (root + 1LL);
        quotient.reserve(large + 1);
        quotient.push_back(0);
        for (int i = 1; i <= large; ++i) quotient.push_back(n / i);
    }

    size_t index(long long x) const {
        assert(0 <= x && x <= n && (x <= root || n / (n / x) == x));
        return x <= root ? size_t(x) : table_size() - n / x;
    }

    template<class Prefix>
    vector<T> prime_sum(Prefix prefix) const {
        vector<T> g(table_size(), T(0));
        for (int i = 1; i <= root; ++i) g[i] = value(U(prefix((long long)i)) - U(1));
        for (size_t i = quotient.size() - 1; i > 0; --i)
            g[g.size() - i] = value(U(prefix(quotient[i])) - U(1));
        for (int p : primes) transform<false>(g, p, value(U(g[p]) - U(g[p - 1])));
        return g;
    }

    template<class PrimePower>
    T sum(vector<T> g, PrimePower f) const {
        assert(g.size() == table_size());
        if (!n) return T(0);
        if constexpr (!word && numeric_limits<T>::is_bounded) {
            vector<T> powers;
            for (auto it = primes.rbegin(); it != primes.rend(); ++it) {
                int p = *it;
                powers.clear();
                for (long long x = n; x >= p; x /= p) powers.push_back(f(p, int(powers.size()) + 1));
                T before = g[p];
                for_quotients<false>(p, [&](size_t l, size_t r, size_t j) {
                    for (int e = 1; ; ++e) {
                        T diff = powers[e - 1] * (g[j] - before) + powers[e];
                        for (size_t i = l; i < r; ++i) g[i] += diff;
                        long long x = j <= size_t(root) ? (long long)j : quotient[g.size() - j];
                        if (x < 1LL * p * p) break;
                        j = index(x / p);
                    }
                });
            }
            return g.back() + T(1);
        }
        vector<T> delta;
        delta.reserve(2 * primes.size());
        vector<int> offset(primes.size());
        for (int i = int(primes.size()) - 1; i >= 0; --i) {
            int p = primes[i], e = 2;
            T w = f(p, 1), prev = w;
            offset[i] = delta.size();
            for (long long x = n / p; x >= p; x /= p) {
                T y = f(p, e++);
                delta.push_back(value(U(y) - U(prev) * U(w)));
                prev = y;
            }
            transform<true>(g, p, w);
        }
        auto dfs = [&](auto&& self, long long x, int k) -> U {
            U res = U(g[index(x)]) + U(1);
            for (int i = k; i < int(primes.size()); ++i) {
                int p = primes[i];
                if (1LL * p * p > x) break;
                long long y = x / (1LL * p * p);
                for (int j = offset[i]; ; ++j, y /= p) {
                    res += U(delta[j]) * self(self, y, i + 1);
                    if (y < p) break;
                }
            }
            return res;
        };
        return value(dfs(dfs, n, 0));
    }
};

#endif

/**
 * @brief 乗法的関数の総和(Min_25 篩)
 */
