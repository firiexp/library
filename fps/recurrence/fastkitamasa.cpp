#ifndef FIRIEXP_LIBRARY_FPS_RECURRENCE_FASTKITAMASA_CPP
#define FIRIEXP_LIBRARY_FPS_RECURRENCE_FASTKITAMASA_CPP

#ifndef assert
#include <cassert>
#endif
#include <utility>

template<class Poly>
class FastKitamasa {
    Poly modulus, reversed_inverse;
    int degree;

    template<class P>
    static constexpr auto supports_ntt(int) -> decltype(firiexp_ntt(std::declval<P &>(), false), true) {
        return true;
    }
    template<class>
    static constexpr bool supports_ntt(...) { return false; }
    static constexpr bool has_ntt = supports_ntt<Poly>(0);

    Poly square_mod(const Poly &a, const Poly &inverse, const Poly &factor) const {
        Poly product = a * a;
        Poly high(inverse.size());
        for (int i = 0; i < degree - 1; ++i) high[i] = product[2 * degree - 2 - i];
        firiexp_ntt(high, false);
        for (int i = 0; i < inverse.size(); ++i) high[i] *= inverse[i];
        firiexp_ntt(high, true);
        Poly quotient(factor.size());
        for (int i = 0; i < degree - 1; ++i) quotient[i] = high[degree - 2 - i];
        firiexp_ntt(quotient, false);
        for (int i = 0; i < factor.size(); ++i) quotient[i] *= factor[i];
        firiexp_ntt(quotient, true);
        for (int i = 0; i < degree; ++i) product[i] -= quotient[i];
        for (int i = factor.size(); i < product.size(); ++i) product[i - factor.size()] += product[i];
        product.v.resize(degree);
        return product;
    }

public:
    explicit FastKitamasa(Poly f) : modulus(std::move(f)), degree(modulus.size() - 1) {
        assert(degree >= 1 && modulus[degree] != 0);
        if (modulus[degree] != 1) {
            auto scale = modulus[degree].inv();
            for (auto &x : modulus.v) x *= scale;
        }
        if (degree > 1) reversed_inverse = modulus.rev().inv(degree - 1);
    }

    Poly multiply_mod(const Poly &a, const Poly &b) const {
        assert(a.size() <= degree && b.size() <= degree);
        Poly product = a * b;
        int terms = product.size() - degree;
        if (terms <= 0) {
            product.v.resize(degree);
            return product;
        }
        Poly high(terms);
        for (int i = 0; i < terms; ++i) high[i] = product[product.size() - 1 - i];
        Poly quotient = (high * reversed_inverse).rev(terms);
        Poly removed = modulus * quotient;
        Poly result(degree);
        for (int i = 0; i < degree; ++i) result[i] = product[i] - removed[i];
        return result;
    }

    Poly kitamasa(long long n) const {
        assert(n >= 0);
        Poly result(degree);
        if (degree == 1) {
            result[0] = (-modulus[0]).pow(n);
            return result;
        }
        int bits = 0;
        while ((n >> bits) >= degree) ++bits;
        result[n >> bits] = 1;
        if (bits == 0) return result;
        Poly inverse, factor;
        if constexpr (has_ntt) {
            if (degree >= 64 && bits > 1) {
                int length = 1;
                while (length < degree) length <<= 1;
                inverse = reversed_inverse.pre(2 * length);
                factor = modulus.pre(length);
                if (length == degree) factor[0] += 1;
                firiexp_ntt(inverse, false);
                firiexp_ntt(factor, false);
            }
        }
        auto square = [&](const Poly &a) {
            if constexpr (has_ntt) {
                if (inverse.size()) return square_mod(a, inverse, factor);
            }
            return multiply_mod(a, a);
        };
        while (bits > 0) {
            --bits;
            result = square(result);
            if ((n >> bits) & 1) {
                auto leading = result[degree - 1];
                for (int i = degree - 1; i > 0; --i) result[i] = result[i - 1] - leading * modulus[i];
                result[0] = -leading * modulus[0];
            }
        }
        return result;
    }
};

#endif

/**
 * @brief 多項式剰余の冪計算(高速Kitamasa法)
 */
