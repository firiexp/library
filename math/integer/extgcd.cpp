#ifndef FIRIEXP_LIBRARY_MATH_INTEGER_EXTGCD_CPP
#define FIRIEXP_LIBRARY_MATH_INTEGER_EXTGCD_CPP

template<typename T>
T extgcd(T a, T b, T &x, T &y) {
    x = 0;
    y = 1;
    T u = 1, v = 0;
    while (a != 0) {
        if (a == 1 || a == -1) {
            x = a * u;
            y = a * v;
            return 1;
        }
        T q = b / a;
        std::swap(x -= q * u, u);
        std::swap(y -= q * v, v);
        std::swap(b -= q * a, a);
    }
    if (b < 0) {
        x = -x;
        y = -y;
        return -b;
    }
    return b;
}

#endif

/**
 * @brief 拡張ユークリッド互除法(Extended GCD)
 */
