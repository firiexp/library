#ifndef FIRIEXP_LIBRARY_FPS_RECURRENCE_FASTKITAMASA_CPP
#define FIRIEXP_LIBRARY_FPS_RECURRENCE_FASTKITAMASA_CPP

#ifndef assert
#include <cassert>
#endif
#include <utility>

template<class Poly>
class FastKitamasa {
    Poly modulus;
    int degree;
    struct Inverse {
        std::once_flag flag;
        Poly value;
    };
    std::shared_ptr<Inverse> cache;

    const Poly &inverse_reversed() const {
        std::call_once(cache->flag, [&] { cache->value = modulus.rev().inv(degree - 1); });
        return cache->value;
    }

    template<class P>
    static constexpr auto supports_ntt(int) -> decltype(firiexp_ntt(std::declval<P &>(), false), true) {
        return true;
    }
    template<class>
    static constexpr bool supports_ntt(...) { return false; }
    static constexpr bool has_ntt = supports_ntt<Poly>(0);

    Poly monomial(int power) const {
        Poly value(degree);
        if (power < degree) value[power] = 1;
        else {
            Poly removed = modulus * inverse_reversed().rev(power - degree + 1);
            for (int i = 0; i < degree; ++i) value[i] = -removed[i];
        }
        return value;
    }

    void square_small(Poly &a) const {
        a.v.resize(2 * degree - 1);
        for (int i = degree - 1; i >= 0; --i) {
            auto x = a[i];
            a[i] = 0;
            a[2 * i] += x * x;
            x += x;
            for (int j = 0; j < i; ++j) a[i + j] += x * a[j];
        }
        for (int i = degree - 2; i >= 0; --i)
            for (int j = 0; j < degree; ++j) a[i + j] -= a[i + degree] * modulus[j];
        a.v.resize(degree);
    }

    void square_mod(Poly &a, const Poly &inverse, const Poly &factor, Poly &work) const {
        a *= a;
        work.v.assign(a.v.begin() + degree, a.v.end());
        for (auto f : {&inverse, &factor}) {
            work.v.resize(f->size());
            firiexp_ntt(work, false);
            for (int i = 0; i < f->size(); ++i) work[i] *= (*f)[i];
            firiexp_ntt(work, true);
        }
        for (int i = 0; i < degree; ++i) a[i] -= work[i];
        for (int i = factor.size(); i < a.size(); ++i) a[i - factor.size()] += a[i];
        a.v.resize(degree);
    }

    void shift(Poly &result) const {
        auto leading = result[degree - 1];
        for (int i = degree - 1; i > 0; --i) result[i] = result[i - 1] - leading * modulus[i];
        result[0] = -leading * modulus[0];
    }

    Poly reduce(Poly prod) const {
        int terms = prod.size() - degree;
        if (terms <= 0) {
            prod.v.resize(degree);
            return prod;
        }
        const Poly &inv_rev = inverse_reversed();
        Poly high(terms);
        for (int i = 0; i < terms; ++i) high[i] = prod[prod.size() - 1 - i];
        high *= inv_rev;
        high.v.resize(terms);
        for (int i = 0; i < terms / 2; ++i) std::swap(high[i], high[terms - 1 - i]);
        high *= modulus;
        prod.v.resize(degree);
        for (int i = 0; i < degree; ++i) prod[i] -= high[i];
        return prod;
    }

    Poly scaled_power(Poly &factor, long long n, int bits) const {
        int len = factor.size() / 2;
        Poly even(len);
        even[0] = factor[len];
        for (int i = 1; i < len; ++i) even[i] = even[i - 1] * factor[len + i];
        if (even[len - 1] == 0) return {};
        auto inverse = even[len - 1].inv();
        for (int i = len - 1; i > 0; --i) {
            auto x = factor[len + i];
            factor[len + i] = inverse * even[i - 1];
            inverse *= x;
        }
        factor[len] = inverse;
        Poly twist(2 * len);
        twist[len] = len;
        firiexp_ntt(twist, true);
        int k = n >> bits;
        Poly value;
        if (len + k <= 2 * degree - 2) value = monomial(len + k);
        else {
            value = monomial(len);
            value.v.insert(value.v.begin(), k, 0);
            value = reduce(std::move(value));
        }
        value[k] += 1;
        for (;;) {
            value.v.resize(2 * len);
            firiexp_ntt(value, false);
            if (bits) for (auto &x : value.v) x *= x;
            for (int i = 0; i < len; ++i) {
                even[i] = value[i] * twist[0];
                value[i] = value[len + i] * factor[len + i];
            }
            value.v.resize(len);
            firiexp_ntt(value, true);
            for (int i = 0; i < len; ++i) value[i] *= twist[i];
            firiexp_ntt(value, false);
            for (int i = 0; i < len; ++i) value[i] = even[i] - value[i] * factor[i];
            firiexp_ntt(value, true);
            value.v.resize(degree);
            if (!bits) return value;
            if ((n >> --bits) & 1) shift(value);
        }
    }

public:
    explicit FastKitamasa(Poly f) : modulus(std::move(f)), degree(modulus.size() - 1) {
        assert(degree >= 1 && modulus[degree] != 0);
        if (modulus[degree] != 1) {
            auto scale = modulus[degree].inv();
            for (auto &x : modulus.v) x *= scale;
        }
        if (degree > 1) cache = std::make_shared<Inverse>();
    }

    Poly multiply_mod(const Poly &a, const Poly &b) const {
        assert(a.size() <= degree && b.size() <= degree);
        return reduce(a * b);
    }

    Poly kitamasa(long long n) const {
        assert(n >= 0);
        if (n < degree) return monomial(n);
        if (degree == 1) {
            Poly result(1);
            result[0] = (-modulus[0]).pow(n);
            return result;
        }
        int bits = 0;
        while ((n >> bits) >= degree) ++bits;
        Poly inverse, factor;
        if constexpr (has_ntt) {
            if (degree >= 64 && bits > 2) {
                int len = 1;
                while (len < degree) len <<= 1;
                factor = modulus.pre(2 * len);
                firiexp_ntt(factor, false);
                if (bits >= 8) {
                    Poly value = scaled_power(factor, n, bits);
                    if (value.size()) return value;
                }
                inverse = Poly(2 * len);
                const Poly &inv_rev = inverse_reversed();
                inverse[0] = inv_rev[0];
                for (int i = 1; i < degree - 1; ++i) inverse[2 * len - i] = inv_rev[i];
                firiexp_ntt(inverse, false);
                factor.v.resize(len);
            }
        }
        Poly work;
        Poly result = monomial(2 * (n >> bits));
        for (;;) {
            if ((n >> --bits) & 1) shift(result);
            if (!bits) return result;
            if constexpr (has_ntt) {
                if (inverse.size()) {
                    square_mod(result, inverse, factor, work);
                    continue;
                }
            }
            if (degree <= (has_ntt ? 49 : 128)) square_small(result);
            else {
                result *= result;
                result = reduce(std::move(result));
            }
        }
    }
};

#endif

/**
 * @brief 多項式剰余の冪計算(高速Kitamasa法)
 */
