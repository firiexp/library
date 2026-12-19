#ifndef FIRIEXP_LIBRARY_MATH_PRIME_EXACT_DIV_CPP
#define FIRIEXP_LIBRARY_MATH_PRIME_EXACT_DIV_CPP

template<typename T>
struct ExactDiv {
    T t, i, val;
    ExactDiv() {}
    ExactDiv(T n) : t(T(-1) / n), i(n == 2 ? T(t + 1) : mul_inv(n)), val(n) {}
    T mul_inv(T n) {
        T x = n;
        for (int i = 0; i < 5; ++i) x = T(x * (2u - 1u * n * x));
        return x;
    }
    bool divide(T n) const {
        return T(1u * n * i) <= t;
    }
};

#endif

/**
 * @brief 固定した整数の倍数判定(ExactDiv)
 */
