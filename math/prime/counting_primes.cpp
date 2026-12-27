#ifndef FIRIEXP_LIBRARY_MATH_PRIME_COUNTING_PRIMES_CPP
#define FIRIEXP_LIBRARY_MATH_PRIME_COUNTING_PRIMES_CPP

#include "get_prime.cpp"

namespace counting_primes_internal {

constexpr int MAX = 5000000;
constexpr ll LIMIT = (MAX + 1LL) * (MAX + 1LL) - 1;
constexpr int W = 2 * 3 * 5 * 7, C = 48;
constexpr int period = W * 11 * 13 * 17;
constexpr int base = 7;

inline ll isqrt(ll x) {
    unsigned long long n = x, r = sqrt((double)x);
    while ((r + 1) * (r + 1) <= n) ++r;
    while (r * r > n) --r;
    return r;
}

inline ll icbrt(ll x) {
    unsigned long long n = x, r = cbrt((double)x);
    while ((r + 1) * (r + 1) * (r + 1) <= n) ++r;
    while (r * r * r > n) --r;
    return r;
}

inline ll iroot4(ll x) {
    return isqrt(isqrt(x));
}

struct Table {
    static constexpr bool reciprocal = numeric_limits<double>::is_iec559 &&
        numeric_limits<double>::radix == 2 && numeric_limits<double>::digits >= 53;
    vector<int> primes, pi, phi;
    vector<double> inv;
    int slots[W]{}, values[C];

    void init() {
        primes = get_prime(MAX);
        pi.resize(MAX / 2);
        for (int p : primes) pi[(p - 1) / 2] = 1;
        for (int i = 1; i < MAX / 2; ++i) pi[i] += pi[i - 1];
        if constexpr (reciprocal) {
            inv.reserve(primes.size());
            for (int p : primes) inv.push_back(1.0 / p);
        }
        int cnt = 0;
        for (int i = 1; i < W; ++i) {
            if (i % 2 && i % 3 && i % 5 && i % 7) values[cnt++] = i;
            slots[i] = cnt;
        }
        phi.resize(period);
        for (int i = 1; i < period; ++i) {
            bool ok = i % 2 && i % 3 && i % 5 && i % 7 && i % 11 && i % 13 && i % 17;
            phi[i] = phi[i - 1] + ok;
        }
    }

    ll quotient(ll x, int i) const {
        if constexpr (reciprocal) return ll((x + 0.5) * inv[i]);
        return x / primes[i];
    }
    int rank(int x) const { return pi[(unsigned(x) - 1) / 2]; }
    int wheel(int x) const { return x / W * C + slots[x % W]; }
    ll rough(ll x) const { return x / period * phi.back() + phi[x % period]; }
};

struct Sieve {
    const Table &table;
    vector<unsigned long long> mask;
    vector<int> prefix;

    Sieve(const Table &t, int z) : table(t), mask(z ? z / W + 1 : 0, (1ULL << C) - 1) {
        for (int i = 4; i < base; ++i) remove(t.primes[i]);
    }

    void remove(int p, bool update = false) {
        int first = table.wheel(p - 1);
        for (int j = first; j < first + C; ++j) {
            int x = p * (j / C * W + table.values[j % C]);
            if (size_t(x / W) >= mask.size()) break;
            auto bit = 1ULL << (table.slots[x % W] - 1);
            for (size_t b = x / W; b < mask.size(); b += p) {
                if (!(mask[b] & bit)) continue;
                mask[b] ^= bit;
                if (update) {
                    for (size_t k = b + 1; k < prefix.size(); k += k & -k) --prefix[k];
                }
            }
        }
    }

    void build(bool update = false) {
        prefix.resize(mask.size());
        int total = 0;
        for (size_t i = 0; i < mask.size(); ++i) {
            prefix[i] = total;
            total += bitset<64>(mask[i]).count();
        }
        if (update) {
            for (int i = (int)prefix.size() - 1; i > 0; --i) prefix[i] -= prefix[i & (i - 1)];
        }
    }

    int rank(int x, bool update = false) const {
        int b = x / W;
        auto low = (1ULL << table.slots[x % W]) - 1;
        int cnt = bitset<64>(mask[b] & low).count();
        if (!update) return cnt + prefix[b];
        for (; b; b &= b - 1) cnt += prefix[b];
        return cnt;
    }
};

const vector<Sieve> &rows(const Table &table, ll x) {
    static ll bound = 0;
    static vector<Sieve> cache;
    if (x <= bound) return cache;
    bound = max(x, 2 * bound);
    ll c = icbrt(bound);
    int top = min<ll>(MAX, c * (c + 3) + 3);
    Sieve sieve(table, top);
    cache.clear();
    int end = table.rank(iroot4(bound));
    for (int i = base; i < end; ++i) {
        int p = table.primes[i];
        sieve.mask.resize(min<ll>(top, bound / p / p) / W + 1);
        cache.push_back(sieve);
        cache.back().build();
        sieve.remove(p);
    }
    return cache;
}

inline ll count(const Table &t, ll x) {
    const auto &pr = t.primes;
    int cube = icbrt(x);
    int y = max(cube, min<int>((x + MAX - 1) / MAX, pow(x, 0.4)));
    int z = x / y;
    int a = t.rank(y), b = t.rank(isqrt(x)), c = t.rank(cube), v = t.rank(iroot4(x));
    bool dynamic = z > MAX;
    const auto &cache = rows(t, dynamic ? 0 : x);
    Sieve sieve(t, dynamic ? z : 0);
    if (dynamic) sieve.build(true);

    ll ans = a - 1 + t.rough(x);
    for (int i = base; i < a; ++i) ans -= t.rough(t.quotient(x, i));
    for (int i = base; i < v; ++i) {
        const Sieve &row = dynamic ? sieve : cache[i - base];
        int p = pr[i];
        auto visit = [&](auto &&self, ll w, int last, int first, int sign) -> void {
            int cut = last / p;
            for (int j = first; pr[j] <= last; ++j) {
                int q = pr[j];
                ll r = t.quotient(w, j);
                if (q <= cut) {
                    ans += sign * t.rough(r);
                } else {
                    int cnt = r < p * p ? t.rank(r) + 1 : row.rank(r, dynamic) + 4;
                    ans += sign * (cnt - i);
                }
                if (1LL * q * q <= last) self(self, r, last / q, j + 1, -sign);
            }
        };
        visit(visit, t.quotient(x, i), y, i + 1, 1);
        if (dynamic) sieve.remove(p, true);
    }

    ans += 1LL * (a - v) * (a - v - 1) / 2;
    for (int i = v; i < c; ++i) {
        ll w = t.quotient(x, i);
        int h = t.rank(isqrt(w));
        if (a > h) ans += min(a, t.rank(t.quotient(w, i))) - h;
        for (int j = i + 1; j < min(a, h); ++j) {
            int cnt = t.rank(t.quotient(w, j));
            ans += cnt - i;
            if (a > h) ans += min(a, cnt) - h;
        }
    }

    if (dynamic) {
        int end = t.rank(isqrt(z));
        for (int i = v; i < end; ++i) sieve.remove(pr[i]);
        sieve.build();
    }
    for (int i = a; i < b; ++i) {
        int w = t.quotient(x, i);
        ans -= (w <= MAX ? t.rank(w) : sieve.rank(w) + 3) - i;
    }
    return ans;
}

inline Table table;

}

inline long long counting_primes(long long n) {
    if (n < 2) return 0;
    assert(n <= counting_primes_internal::LIMIT);
    using counting_primes_internal::table;
    if (table.pi.empty()) table.init();
    if (n <= counting_primes_internal::MAX) return table.rank(n);
    return counting_primes_internal::count(table, n);
}

#endif

/**
 * @brief 素数数え上げ(Prime Counting)
 */
