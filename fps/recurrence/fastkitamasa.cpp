#ifndef FIRIEXP_LIBRARY_FPS_FASTKITAMASA_CPP
#define FIRIEXP_LIBRARY_FPS_FASTKITAMASA_CPP

#ifndef assert
#include <cassert>
#endif
#include <utility>

template<class Poly>
class FastKitamasa {
    Poly modulus, reversed_inverse;
    int degree;

public:
    explicit FastKitamasa(Poly f) : modulus(std::move(f)), degree(modulus.size() - 1) {
        assert(degree >= 1 && modulus[degree] != 0);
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
        Poly result(degree), x(degree);
        result[0] = 1;
        if (degree == 1) x[0] = -modulus[0] / modulus[1];
        else x[1] = 1;
        while (n != 0) {
            if (n & 1) result = multiply_mod(result, x);
            n >>= 1;
            if (n != 0) x = multiply_mod(x, x);
        }
        return result;
    }
};

#endif

/**
 * @brief 多項式剰余の冪計算(高速Kitamasa法)
 */
