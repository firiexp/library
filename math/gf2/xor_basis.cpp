#ifndef FIRIEXP_LIBRARY_MATH_GF2_XOR_BASIS_CPP
#define FIRIEXP_LIBRARY_MATH_GF2_XOR_BASIS_CPP

template<class T>
struct XorBasis {
    static_assert(is_integral_v<T>, "XorBasis requires integral T");

    using U = make_unsigned_t<T>;
    static constexpr int B = numeric_limits<U>::digits;

    std::array<U, B> basis{};
    int rank = 0;

    int size() const {
        return rank;
    }

    bool empty() const {
        return rank == 0;
    }

    bool add(T x) {
        U y = reduce_unsigned(static_cast<U>(x));
        if (y == 0) return false;

        int p = B - 1;
        while (((y >> p) & 1) == 0) --p;
        for (int i = 0; i < p; ++i) {
            if ((y >> i) & 1) y ^= basis[i];
        }
        basis[p] = y;
        ++rank;
        for (int i = p + 1; i < B; ++i) {
            if ((basis[i] >> p) & 1) basis[i] ^= y;
        }
        return true;
    }

    bool contains(T x) const {
        return reduce_unsigned(static_cast<U>(x)) == 0;
    }

    T get_min(T x = 0) const {
        return static_cast<T>(reduce_unsigned(static_cast<U>(x)));
    }

    T get_max(T x = 0) const {
        U y = static_cast<U>(x);
        for (int i = B - 1; i >= 0; --i) {
            if (basis[i] == 0) continue;
            U z = y ^ basis[i];
            if (z > y) y = z;
        }
        return static_cast<T>(y);
    }

    optional<T> kth(U k) const {
        if (rank < B && k >= (U(1) << rank)) return nullopt;
        U value = 0;
        for (int i = 0; i < B; ++i) {
            if (basis[i] == 0) continue;
            if (k & 1) value ^= basis[i];
            k >>= 1;
        }
        return static_cast<T>(value);
    }

    U order_of_key(T x) const {
        U target = static_cast<U>(x), value = 0, result = 0;
        int remaining = rank;
        for (int i = B - 1; i >= 0; --i) {
            if (basis[i] != 0) {
                --remaining;
                if ((target >> i) & 1) {
                    result += U(1) << remaining;
                    value ^= basis[i];
                }
            } else if (((value ^ target) >> i) & 1) {
                if ((target >> i) & 1) result += U(1) << remaining;
                break;
            }
        }
        return result;
    }

    void merge(const XorBasis &other) {
        for (int i = 0; i < B; ++i) {
            if (other.basis[i] != 0) add(static_cast<T>(other.basis[i]));
        }
    }

    XorBasis intersection(const XorBasis &other) const {
        auto row = basis, from_a = basis;
        XorBasis result;
        for (int i = 0; i < B; ++i) {
            U x = other.basis[i], y = 0;
            if (x == 0) continue;
            for (int j = B - 1; j >= 0; --j) {
                if (((x >> j) & 1) == 0) continue;
                if (row[j] == 0) {
                    row[j] = x;
                    from_a[j] = y;
                    break;
                }
                x ^= row[j];
                y ^= from_a[j];
            }
            if (x == 0) result.add(static_cast<T>(y));
        }
        return result;
    }

private:
    U reduce_unsigned(U x) const {
        for (int i = B - 1; i >= 0; --i) {
            if (((x >> i) & 1) == 0 || basis[i] == 0) continue;
            x ^= basis[i];
        }
        return x;
    }
};

#endif

/**
 * @brief XOR基底(Linear Basis)
 */
