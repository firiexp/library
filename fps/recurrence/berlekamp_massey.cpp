#ifndef FIRIEXP_LIBRARY_FPS_RECURRENCE_BERLEKAMP_MASSEY_CPP
#define FIRIEXP_LIBRARY_FPS_RECURRENCE_BERLEKAMP_MASSEY_CPP

namespace berlekamp_massey_detail {
template<class T>
constexpr unsigned firiexp_canonical_modulus(const T *) { return 0; }
}

template<class T>
vector<T> berlekamp_massey(const vector<T> &s) {
    using berlekamp_massey_detail::firiexp_canonical_modulus;
    constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T *>(nullptr));
    auto it = find_if(s.begin(), s.end(), [](const T &x) { return !(x == T(0)); });
    if (it == s.end()) return {};
    int last = it - s.begin(), l = last + 1;
    vector<T> c(size_t(l) + 1, T(0)), b(1, T(1)), t;
    c[0] = T(1);
    c[l] = -*it;
    T y = *it;
    for (int n = l; n < (int)s.size(); ++n) {
        T d = s[n];
        if constexpr (mod > 1) {
            constexpr auto max_term = 1ULL * (mod - 1) * (mod - 1);
            constexpr int block = min(16ULL, ~0ULL / max_term);
            unsigned long long sum = d.value();
            int i = 1;
            for (; i <= l - block + 1; i += block) {
                unsigned long long z = 0;
                for (int j = 0; j < block; ++j) z += 1ULL * c[i + j].value() * s[n - i - j].value();
                sum += z % mod;
            }
            unsigned long long tail = 0;
            for (; i <= l; ++i) tail += 1ULL * c[i].value() * s[n - i].value();
            d.value() = (sum + tail % mod) % mod;
        } else {
            for (int i = 1; i <= l; ++i) d += c[i] * s[n - i];
        }
        if (d == T(0)) continue;
        int m = n - last;
        bool grow = l <= n / 2 && n + 1 < (int)s.size();
        if (grow) {
            t.reserve(c.capacity());
            t = c;
        }
        T coef = d / y;
        if (c.size() < b.size() + m) c.resize(b.size() + m, T(0));
        if constexpr (mod > 1) {
            unsigned long long neg = mod - coef.value();
            for (int i = 0; i < (int)b.size(); ++i) {
                auto &x = c[i + m].value();
                x = (x + neg * b[i].value()) % mod;
            }
        } else {
            for (int i = 0; i < (int)b.size(); ++i) c[i + m] -= coef * b[i];
        }
        if (grow) {
            l = n + 1 - l;
            b.swap(t);
            y = d;
            last = n;
        }
    }
    c.erase(c.begin());
    for (auto &x : c) x = -x;
    return c;
}

#endif

/**
 * @brief Berlekamp-Massey法
 */
