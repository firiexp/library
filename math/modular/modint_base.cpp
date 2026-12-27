#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_MODINT_BASE_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_MODINT_BASE_CPP

#include "../integer/extgcd.cpp"

template <uint Mod>
struct modint {
    static_assert(Mod != 0, "modulus must be positive");
    uint val;
public:
    static modint raw(int v) { modint x; x.val = v; return x; }
    static constexpr uint get_mod() { return Mod; }
    friend constexpr uint firiexp_canonical_modulus(const modint *) { return Mod; }
    static constexpr uint M() { return Mod; }
    modint() : val(0) {}
    template <class T, class = decltype(declval<T>() % 1LL), enable_if_t<!is_same_v<decay_t<T>, bool>, int> = 0>
    modint(T v) { ll x = (ll)(v % (ll)(Mod)); if (x < 0) x += Mod; val = uint(x); }
    modint(bool v) { val = ((unsigned int)(v) % Mod); }
    uint &value() noexcept { return val; }
    const uint &value() const noexcept { return val; }
    modint& operator++() { val++; if (val == Mod) val = 0; return *this; }
    modint& operator--() { if (val == 0) val = Mod; val--; return *this; }
    modint operator++(int) { modint result = *this; ++*this; return result; }
    modint operator--(int) { modint result = *this; --*this; return result; }
    modint& operator+=(const modint& b) {
        assert(Mod <= (1U << 31));
        val += b.val;
        if (val >= Mod) val -= Mod;
        return *this;
    }
    modint& operator-=(const modint& b) {
        assert(Mod <= (1U << 31));
        val -= b.val;
        if (val >= Mod) val += Mod;
        return *this;
    }
    modint& operator*=(const modint& b) { ull z = val; z *= b.val; val = (uint)(z % Mod); return *this; }
    modint& operator/=(const modint& b) { return *this = *this * b.inv(); }
    modint operator+() const { return *this; }
    modint operator-() const { return modint() - *this; }
    modint pow(long long n) const {
        assert(n >= 0);
        modint x = *this, r = 1;
        while (n) {
            if (n & 1) r *= x;
            x *= x;
            n >>= 1;
        }
        return r;
    }
    modint inv() const {
        ll x, y;
        [[maybe_unused]] ll gcd = extgcd<ll>(val, Mod, x, y);
        assert(gcd == 1);
        return modint(x);
    }
    friend modint operator+(const modint& a, const modint& b) { return modint(a) += b; }
    friend modint operator-(const modint& a, const modint& b) { return modint(a) -= b; }
    friend modint operator*(const modint& a, const modint& b) { return modint(a) *= b; }
    friend modint operator/(const modint& a, const modint& b) { return modint(a) /= b; }
    friend bool operator==(const modint& a, const modint& b) { return a.val == b.val; }
    friend bool operator!=(const modint& a, const modint& b) { return a.val != b.val; }
    template <class Os, class = decltype(declval<Os&>().rdbuf(), declval<Os&>() << 0U)>
    friend Os& operator<<(Os& os, const modint& a) { os << a.val; return os; }
    template <class Is, class = decltype(declval<Is&>().rdbuf(), declval<Is&>() >> declval<long long&>())>
    friend Is& operator>>(Is& is, modint& a) { long long x; if (is >> x) a = modint(x); return is; }
};

#endif

/**
 * @brief modintの共通基底実装
 */
