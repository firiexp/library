#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_MODINT_ARBITRARY_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_MODINT_ARBITRARY_CPP

#include "../integer/extgcd.cpp"

template<int Id = -1>
class dynamic_modint {
    static uint &mod() { static uint mod_ = 0; return mod_; }
    static ull &reciprocal() { static ull reciprocal_ = 0; return reciprocal_; }
public:
    uint val;
    static dynamic_modint raw(int v) { assert(M() != 0); dynamic_modint x; x.val = v; return x; }
    dynamic_modint() : val(0) {}
    template <class T, class = decltype(declval<T>() % 1LL), enable_if_t<!is_same_v<decay_t<T>, bool>, int> = 0>
    dynamic_modint(T v) { assert(M() != 0); ll x = (ll)(v % (ll)(M())); if (x < 0) x += M(); val = uint(x); }
    dynamic_modint(bool v) { assert(M() != 0); val = ((unsigned int)(v) % M()); }
    static uint get_mod() { return M(); }
    static uint M() { return mod(); }
    static void set_mod(uint x) {
        assert(x != 0);
        mod() = x;
#ifdef __SIZEOF_INT128__
        reciprocal() = ~0ULL / x + 1;
#endif
    }
    uint &value() noexcept { return val; }
    const uint &value() const noexcept { return val; }
    dynamic_modint &operator++() { assert(M() != 0); val++; if (val == M()) val = 0; return *this; }
    dynamic_modint &operator--() { assert(M() != 0); if (val == 0) val = M(); val--; return *this; }
    dynamic_modint operator++(int) { dynamic_modint result = *this; ++*this; return result; }
    dynamic_modint operator--(int) { dynamic_modint result = *this; --*this; return result; }
    dynamic_modint &operator+=(const dynamic_modint &b) {
        assert(M() != 0 && M() <= (1U << 31));
        val += b.val;
        if (val >= M()) val -= M();
        return *this;
    }
    dynamic_modint &operator-=(const dynamic_modint &b) {
        assert(M() != 0 && M() <= (1U << 31));
        val -= b.val;
        if (val >= M()) val += M();
        return *this;
    }
    dynamic_modint &operator*=(const dynamic_modint &b) {
        assert(M() != 0);
        ull z = (ull)val * b.val;
#ifdef __SIZEOF_INT128__
        ull q = (unsigned __int128)z * reciprocal() >> 64;
        ull y = q * M();
        val = uint(z - y + (z < y ? M() : 0));
#else
        val = uint(z % M());
#endif
        return *this;
    }
    dynamic_modint &operator/=(const dynamic_modint &b) { return *this = *this * b.inv(); }
    dynamic_modint operator+() const { return *this; }
    dynamic_modint operator-() const { return dynamic_modint() - *this; }
    dynamic_modint pow(long long n) const {
        assert(n >= 0);
        dynamic_modint x = *this, r = 1;
        while (n) {
            if (n & 1) r *= x;
            x *= x;
            n >>= 1;
        }
        return r;
    }
    dynamic_modint inv() const {
        assert(M() != 0);
        ll x, y;
        [[maybe_unused]] ll gcd = extgcd<ll>(val, M(), x, y);
        assert(gcd == 1);
        return dynamic_modint(x);
    }
    friend dynamic_modint operator+(const dynamic_modint &a, const dynamic_modint &b) { return dynamic_modint(a) += b; }
    friend dynamic_modint operator-(const dynamic_modint &a, const dynamic_modint &b) { return dynamic_modint(a) -= b; }
    friend dynamic_modint operator*(const dynamic_modint &a, const dynamic_modint &b) { return dynamic_modint(a) *= b; }
    friend dynamic_modint operator/(const dynamic_modint &a, const dynamic_modint &b) { return dynamic_modint(a) /= b; }
    friend bool operator==(const dynamic_modint &a, const dynamic_modint &b) { return a.val == b.val; }
    friend bool operator!=(const dynamic_modint &a, const dynamic_modint &b) { return a.val != b.val; }
    template <class Os, class = decltype(declval<Os&>().rdbuf(), declval<Os&>() << 0U)>
    friend Os& operator<<(Os& os, const dynamic_modint &a) { os << a.val; return os; }
    template <class Is, class = decltype(declval<Is&>().rdbuf(), declval<Is&>() >> declval<long long&>())>
    friend Is& operator>>(Is& is, dynamic_modint &a) { long long x; if (is >> x) a = dynamic_modint(x); return is; }
};
using dynamic_mint = dynamic_modint<>;

/**
 * @brief modint(任意MOD)
 */

#endif
