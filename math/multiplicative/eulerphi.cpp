#ifndef FIRIEXP_LIBRARY_MATH_MULTIPLICATIVE_EULERPHI_CPP
#define FIRIEXP_LIBRARY_MATH_MULTIPLICATIVE_EULERPHI_CPP

namespace eulerphi_detail {
struct Primes {
    struct Entry { unsigned p, inv, limit; };
    Entry data[6541]{};
    constexpr Primes() {
        bool marked[32768]{};
        int n = 0;
        for (unsigned p = 3; p < 65536; p += 2) {
            if (marked[p / 2]) continue;
            unsigned inv = p;
            for (int i = 0; i < 4; ++i) inv *= 2 - p * inv;
            data[n++] = {p, inv, ~0U / p};
            if (p < 256) {
                for (unsigned q = p * p; q < 65536; q += p + p) marked[q / 2] = true;
            }
        }
    }
};
inline constexpr Primes primes{};

inline unsigned phi32(unsigned x) {
    unsigned phi = x;
    if (!(x & 1)) {
        phi >>= 1;
        do x >>= 1; while (!(x & 1));
    }
    for (auto [p, inv, limit] : primes.data) {
        if (p * p > x) break;
        if (x * inv > limit) continue;
        phi -= phi * inv;
        do x *= inv; while (x * inv <= limit);
    }
    return x > 1 ? phi - phi / x : phi;
}

template<class T>
inline T phi_wide(T x) {
    T phi = x;
    auto remove = [&](T p) {
        if (x % p != 0) return;
        phi -= phi / p;
        do x /= p; while (x % p == 0);
    };
    remove(2);
    for (auto t : eulerphi_detail::primes.data) {
        if (T(t.p * t.p) > x) break;
        remove(t.p);
    }
    for (T p = 65537; p <= x / p; p += 6) {
        remove(p);
        remove(p + 2);
    }
    return x > 1 ? phi - phi / x : phi;
}
}

template<class T>
inline T eulerphi(T x) {
    static_assert(!std::is_same_v<T, bool>);
    assert(x >= 1);
    if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8) {
        auto n = static_cast<unsigned long long>(x);
        if (n <= ~0U) return eulerphi_detail::phi32(n);
        return eulerphi_detail::phi_wide(n);
    } else {
        return eulerphi_detail::phi_wide(x);
    }
}

template<class T>
inline T eulerphi_from_factors(const vector<T> &factors) {
    T phi = 1, previous = 0;
    for (T p : factors) {
        assert(p > 1 && p >= previous);
        T factor = p == previous ? p : p - 1;
        if constexpr (std::numeric_limits<T>::is_bounded) {
            assert(phi <= std::numeric_limits<T>::max() / factor);
        }
        phi *= factor;
        previous = p;
    }
    return phi;
}

/**
 * @brief オイラーのφ関数(Euler Phi)
 */

#endif
