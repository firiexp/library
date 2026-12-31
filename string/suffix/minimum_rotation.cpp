#ifndef FIRIEXP_LIBRARY_STRING_SUFFIX_MINIMUM_ROTATION_CPP
#define FIRIEXP_LIBRARY_STRING_SUFFIX_MINIMUM_ROTATION_CPP

namespace minimum_rotation_detail {

template<class Seq>
inline int find(const Seq& s) {
    size_t n = s.size();
    assert(n <= size_t(numeric_limits<int>::max()));
    using T = typename Seq::value_type;
    auto less = [&](size_t a, size_t b) {
        if constexpr (is_same_v<Seq, string>) return (unsigned char)s[a] < (unsigned char)s[b];
        else return s[a] < s[b];
    };
    size_t i = 0, j = 1;
    while (j < n) {
        while (less(i, j)) {
            if (++j == n) return int(i);
        }
        if (less(j, i)) {
            i = j++;
            continue;
        }
        size_t k = 1;
        while (k < n) {
            size_t a = i + k, b = j + k;
            if (a >= n) a -= n;
            if (b >= n) b -= n;
            if constexpr (is_integral_v<T> && !is_same_v<T, bool>) {
                constexpr size_t step = 16;
                size_t span = n - max(k, max(a, b));
                while (span >= step && !memcmp(s.data() + a, s.data() + b, step * sizeof(T))) {
                    k += step;
                    a += step;
                    b += step;
                    span -= step;
                }
                if (!span) continue;
            }
            if (less(a, b)) {
                j += k + 1;
                break;
            }
            if (less(b, a)) {
                size_t next = max(i + k, j) + 1;
                i = j;
                j = next;
                break;
            }
            ++k;
        }
        if (k == n) break;
    }
    return int(i);
}

}

inline int minimum_rotation_index(const string& s) {
    return minimum_rotation_detail::find(s);
}

template<class T>
inline int minimum_rotation_index(const vector<T>& s) {
    return minimum_rotation_detail::find(s);
}

#endif

/**
 * @brief 最小巡回シフト
 */
