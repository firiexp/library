#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_FACTORIAL_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_FACTORIAL_CPP

#include "../modular/modint_base.cpp"

#ifndef FIRIEXP_LIBRARY_MINT_ALIAS_DEFINED
using mint = modint<MOD>;
#define FIRIEXP_LIBRARY_MINT_ALIAS_DEFINED
#endif

template <class Mint = mint>
class Factorial {
    inline static vector<Mint> facts, factinv, invs;

    inline static uint mod = 0;
    inline static int limit = 0;

    template<int D>
    static void products(vector<Mint> &a, int i, int end) {
        while (i != end) {
            int j = i + D;
            Mint x = a[i], k = Mint::raw(max(i, j));
            a[j] = x * k;
            if (j == end) break;
            i = j + D;
            a[i] = x * (k * Mint::raw(max(i, j)));
        }
    }

    static void grow(int n) {
        if (mod != Mint::get_mod()) {
            mod = Mint::get_mod();
            facts.assign(1, Mint(1));
            factinv.assign(1, Mint(1));
            invs.clear();
            limit = 0;
        }
        if (n <= limit) return;
        limit = n;
        uint old = facts.size();
        if (uint(n) < old) return;
        uint last = min(mod - 1, max(uint(n), old + min(old, 128U) - 1));
        if (last < old) return;
        facts.resize(last + 1);
        factinv.resize(last + 1);
        products<1>(facts, old - 1, last);
        ll x, y;
        if (invs.empty() && extgcd<ll>(facts[last].value(), mod, x, y) == 1) {
            factinv[last] = Mint(x);
            products<-1>(factinv, last, old);
        } else {
            uint first = max(2U, uint(invs.size()));
            invs.resize(last + 1);
            invs[1] = 1;
            for (uint i = first; i <= last; ++i) invs[i] = -Mint::raw(mod / i) * invs[mod % i];
            for (uint i = old; i <= last; ++i) factinv[i] = factinv[i - 1] * invs[i];
        }
    }

    static void expand(int n) {
        assert(Mint::get_mod() && Mint::get_mod() <= (1U << 31));
        if (n > limit || mod != Mint::get_mod()) grow(n);
    }
public:
    explicit Factorial(int n = 0) { expand(n); }

    void ensure(int n) const { expand(n); }

    int max_n() const {
        expand(0);
        return limit;
    }
    Mint fact(int k) const {
        if (k < 0) return k == numeric_limits<int>::min() ? Mint(0) : inv_fact(-k);
        if (uint(k) >= Mint::get_mod()) return 0;
        expand(k);
        return facts[k];
    }
    Mint inv_fact(int k) const {
        if (uint(k) >= Mint::get_mod()) return 0;
        expand(k);
        return factinv[k];
    }
    Mint inv(int k) const {
        if (k < 0) return 0;
        k %= Mint::get_mod();
        if (!k) return 0;
        expand(k);
        return invs.empty() ? facts[k - 1] * factinv[k] : invs[k];
    }
    Mint operator[](int k) const { return fact(k); }

    Mint C(int n, int k) const {
        if (n < 0 || k < 0 || n < k) return 0;
        assert(uint(n) < Mint::get_mod());
        expand(n);
        return facts[n] * factinv[k] * factinv[n - k];
    }
    Mint large_C(long long n, long long k) const {
        if (n < 0 || k < 0 || n < k) return 0;
        long long t = min(k, n - k);
        assert(t < Mint::get_mod() && t < numeric_limits<int>::max());
        long long r = n % Mint::get_mod();
        if (r < t) return 0;
        Mint a = inv_fact(int(t)), b = 1;
        if (r <= limit) return a * facts[r] * factinv[r - t];
        for (; t >= 2; t -= 2) {
            a *= Mint::raw(r--);
            b *= Mint::raw(r--);
        }
        if (t) a *= Mint::raw(r);
        return a * b;
    }
    Mint P(int n, int k) const {
        if (n < 0 || k < 0 || n < k) return 0;
        assert(uint(n) < Mint::get_mod());
        expand(n);
        return facts[n] * factinv[n - k];
    }
    Mint H(int n, int k) const {
        if (n < 0 || k < 0) return 0;
        if (k == 0) return 1;
        if (n == 0) return 0;
        assert(uint(n - 1) + k < Mint::get_mod());
        return C(n - 1 + k, k);
    }
};

/**
 * @brief 階乗・二項係数(Factorial)
 */

#endif
