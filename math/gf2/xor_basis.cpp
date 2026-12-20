#ifndef FIRIEXP_LIBRARY_MATH_GF2_XOR_BASIS_CPP
#define FIRIEXP_LIBRARY_MATH_GF2_XOR_BASIS_CPP

template<class T>
struct XorBasis {
    static_assert(is_integral_v<T>, "XorBasis requires integral T");

    using U = make_unsigned_t<T>;
    static constexpr int B = numeric_limits<U>::digits;

    std::array<U, B> basis{};
    int rank = 0;
    U pivots = 0;

    int size() const {
        return rank;
    }

    bool empty() const {
        return rank == 0;
    }

    bool add(T x) {
        U y = reduce_unsigned(static_cast<U>(x));
        if (y == 0) return false;

        int p = highest(y);
        basis[p] = y;
        pivots |= U(1) << p;
        ++rank;
        for (int i = p + 1; i < B; ++i) {
            basis[i] ^= (U(0) - ((basis[i] >> p) & 1)) & y;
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
        U y = ~static_cast<U>(x);
        return static_cast<T>(U(~reduce_unsigned(y)));
    }

    optional<T> kth(U k) const {
        if (rank < B && k >= (U(1) << rank)) return nullopt;
        if (rank == B) return static_cast<T>(k);
        if (rank == 0) return T(0);
        U value = 0;
        for (int i = lowest(pivots), last = highest(pivots); i <= last; ++i) {
            if (basis[i] == 0) continue;
            if (k & 1) value ^= basis[i];
            k >>= 1;
        }
        return static_cast<T>(value);
    }

    U order_of_key(T x) const {
        if (rank == B) return static_cast<U>(x);
        U target = static_cast<U>(x), value = 0, result = 0;
        int remaining = rank;
        for (int i = B - 1; i >= 0; --i) {
            if (basis[i] == 0) {
                if (((value ^ target) >> i) & 1) break;
                continue;
            }
            U bit = (target >> i) & 1;
            result |= bit << --remaining;
            value ^= (U(0) - bit) & basis[i];
        }
        if (value < target) result += U(1) << remaining;
        return result;
    }

    void merge(const XorBasis &other) {
        for (U mask = other.pivots; mask; mask &= mask - 1) {
            add(static_cast<T>(other.basis[lowest(mask)]));
        }
    }

    XorBasis intersection(const XorBasis &other) const {
        if (empty() || other.empty()) return {};
        if (rank == B) return other;
        if (other.rank == B) return *this;
        auto row = basis, from_a = basis;
        XorBasis result;
        for (U mask = other.pivots; mask; mask &= mask - 1) {
            U x = other.basis[lowest(mask)], y = 0;
            while (x) {
                int j = highest(x);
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
    static int highest(U x) {
        if constexpr (B > 64) {
            if (x >> 64) return 127 - __builtin_clzll(x >> 64);
        }
        return 63 - __builtin_clzll(x);
    }

    static int lowest(U x) {
        if constexpr (B > 64) {
            if (!static_cast<unsigned long long>(x)) return 64 + __builtin_ctzll(x >> 64);
        }
        return __builtin_ctzll(x);
    }

    U reduce_unsigned(U x) const {
        if (rank == B) return 0;
        for (U mask = x & pivots; mask; mask &= mask - 1) x ^= basis[lowest(mask)];
        return x;
    }
};

#endif

/**
 * @brief XOR基底(Linear Basis)
 */
