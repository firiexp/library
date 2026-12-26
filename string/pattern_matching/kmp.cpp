#ifndef FIRIEXP_LIBRARY_STRING_PATTERN_MATCHING_KMP_CPP
#define FIRIEXP_LIBRARY_STRING_PATTERN_MATCHING_KMP_CPP

#include "../../util/internal/simd.cpp"
#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>
#endif

namespace kmp_detail {
inline int length(size_t n) {
    assert(n <= size_t(numeric_limits<int>::max()));
    return int(n);
}

template<class T>
inline constexpr bool bytes = is_same_v<T, string> || is_same_v<T, string_view> || is_same_v<T, vector<char>>;

template<class T>
inline constexpr bool integers = false;

template<class T>
inline constexpr bool integers<vector<T>> = is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8;

inline constexpr int border_bits = numeric_limits<unsigned>::digits - 1;

inline int short_borders(const char *s, int n, int *table) {
    if (n < 8192) return 1;
    char a = s[0], b = a;
    unsigned mask = 0;
    for (int j = 0; j < border_bits; ++j) {
        if (s[j] == a) mask |= 2U << j;
        else if (b == a) b = s[j];
        else if (s[j] != b) return 1;
    }
    if (a == b) return 1;
    unsigned state = 1;
    int i = 1;
    while (i < n && !(state >> border_bits)) {
        unsigned x = s[i] == a, y = s[i] == b;
        unsigned hit = (mask ^ -y) & -(x | y);
        state = (state << 1 & hit) | 1;
        table[++i] = border_bits - __builtin_clz(state);
    }
    return i;
}

inline void borders(const char *s, int n, int *table) {
    int i = short_borders(s, n, table);
    for (int j = table[i]; i < n;) {
        if (s[i] == s[j]) {
            table[++i] = ++j;
            if (j == 16 || j == border_bits + 1) {
                while (n - i >= 32 && !char_traits<char>::compare(s + i, s + j, 32)) {
                    iota(table + i + 1, table + i + 33, unsigned(j + 1));
                    i += 32;
                    j += 32;
                }
            }
        } else {
            if (j == 0 && n - i >= 16 && s[i + 1] != s[0]) {
                auto ptr = char_traits<char>::find(s + i + 2, n - i - 2, s[0]);
                if (!ptr) break;
                i = int(ptr - s);
                continue;
            }
            if (j >= 4 && table[j] == j - 1) {
                if (s[i] != s[0]) j = 0;
            } else {
                do j = table[j]; while (j >= 0 && !(s[i] == s[j]));
                ++j;
            }
            table[++i] = j;
        }
    }
}

template<class Sequence>
inline vector<int> failure(const Sequence &s) {
    int n = length(s.size());
    vector<int> table(size_t(n) + 1);
    table[0] = -1;
    int j = 0;
    for (int i = 1; i < n; ++i) {
        if (s[i] == s[j]) {
            table[i] = table[j];
            ++j;
        } else {
            table[i] = j;
            do j = table[j]; while (j >= 0 && !(s[i] == s[j]));
            ++j;
        }
    }
    if (n) table[n] = j;
    return table;
}

template<class Emit>
inline int periodic(const char *s, int n, int m, int last, int start, Emit emit) {
    if (last < 0) return start;
    int period = start - last, end = n;
    if (char_traits<char>::compare(s + last, s + start, n - start)) {
        end = start;
        while (end < n) {
            int len = min(32, n - end);
            if (char_traits<char>::compare(s + end, s + end - period, len)) break;
            end += len;
        }
    }
    int next = start;
    for (long long j = start; j <= end - m; j += period) {
        emit(int(j));
        next = int(j) + 1;
    }
    return end == n ? n - m + 1 : next;
}

#if FIRIEXP_HAS_X86_SIMD
__attribute__((target("avx2"))) inline __m256i equal_bytes(const char *s, char c) {
    __m256i x = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(s));
    return _mm256_cmpeq_epi8(x, _mm256_set1_epi8(c));
}

template<class Emit>
__attribute__((target("avx2"))) inline int avx_filter(const char *s, int n, const char *p, int m, Emit emit) {
    int bound = n - m + 1, budget = n, offset = 0, last = -1;
    while (offset < m - 1 && p[offset] == *p) ++offset;
    for (int i = 0; i < bound;) {
        int a = min(i, bound - 32);
        __m256i hit = equal_bytes(s + a, p[0]);
        if (m > 1) hit = _mm256_and_si256(hit, equal_bytes(s + a + m - 1, p[m - 1]));
        if (m <= 32) {
            for (int j = 1; j < m - 1; ++j) hit = _mm256_and_si256(hit, equal_bytes(s + a + j, p[j]));
        } else {
            hit = _mm256_and_si256(hit, equal_bytes(s + a + offset, p[offset]));
            hit = _mm256_and_si256(hit, equal_bytes(s + a + m / 2, p[m / 2]));
        }
        unsigned mask = unsigned(_mm256_movemask_epi8(hit)) & (~0U << (i - a));
        while (mask) {
            int start = a + __builtin_ctz(mask);
            mask &= mask - 1;
            if (m > 32) {
                if (char_traits<char>::compare(s + start, p, 16)) continue;
                if (budget < m) return periodic(s, n, m, last, start, emit);
                budget -= m;
                if (char_traits<char>::compare(s + start + 16, p + 16, m - 16)) continue;
            }
            last = start;
            emit(start);
        }
        i = a + 32;
    }
    return bound;
}
#endif

template<class Emit>
inline int filter(const char *s, int n, const char *p, int m, Emit emit) {
#if FIRIEXP_HAS_X86_SIMD
    if (FIRIEXP_SIMD_HAS_AVX2()) return avx_filter(s, n, p, m, emit);
#endif
    int bound = n - m + 1;
    if (!char_traits<char>::find(s + m - 1, bound, p[m - 1])) return bound;
    if (m == 1) return 0;
    if (s[0] == *p && !char_traits<char>::compare(s, p, m)) {
        emit(0);
        auto next = char_traits<char>::find(s + 1, bound - 1, p[0]);
        if (!next) return bound;
        return periodic(s, n, m, 0, int(next - s), emit);
    }
    int left = 0, right = m - 1;
    while (left < right && p[left] == *p) ++left;
    while (left < right && p[right] == *p) --right;
    int i = 0, last = -1, budget = n;
    while (i < bound && budget >= 16) {
        auto hit = char_traits<char>::find(s + i + left, bound - i, p[left]);
        if (!hit) return bound;
        i = int(hit - s) - left;
        budget -= 16;
        if (s[i + m - 1] == p[m - 1] && s[i + right] == p[right] && s[i] == *p) {
            if (budget < m) return periodic(s, n, m, last, i, emit);
            budget -= m;
            if (!char_traits<char>::compare(s + i, p, m)) {
                last = i;
                emit(i);
            }
        }
        if (last < 0 && i < 8) return 0;
        ++i;
    }
    return i;
}

template<class Text, class Pattern, class Emit>
inline int search(const Text &text, const Pattern &p, const vector<int> &t, int j, Emit emit, size_t i = 0) {
    size_t n = text.size();
    int m = int(p.size());
    while (i < n) {
        if (!(text[i] == p[j])) {
            if constexpr (bytes<Text> && bytes<Pattern>) {
                if (j == 0) {
                    ++i;
                    if (n - i >= 8) {
                        auto ptr = char_traits<char>::find(text.data() + i, n - i, p[0]);
                        if (!ptr) break;
                        i = ptr - text.data();
                    }
                    continue;
                }
            }
            do j = t[j]; while (j >= 0 && !(text[i] == p[j]));
        }
        ++i;
        if (++j == m) {
            j = t[m];
            emit(i);
        }
    }
    return j;
}

inline vector<int> positions(size_t n) {
    vector<int> a(n);
    iota(a.begin(), a.end(), 0U);
    return a;
}
}

template<class Sequence>
#if defined(__clang__)
__attribute__((always_inline))
#endif
inline auto kmp_table(const Sequence &s) -> decltype(s.size(), vector<int>()) {
    int n = kmp_detail::length(s.size());
    if (n == 1) return {-1, 0};
    vector<int> table(size_t(n) + 1);
    table[0] = -1;
    if constexpr (kmp_detail::bytes<Sequence>) {
        if (n > 32) {
            kmp_detail::borders(s.data(), n, table.data());
            return table;
        }
    }
    for (int i = 1, j = 0; i < n; ++i) {
        while (j >= 0 && !(s[i] == s[j])) j = table[j];
        table[i + 1] = ++j;
    }
    return table;
}

inline vector<int> kmp_table(const char *s) {
    assert(s);
    return kmp_table(string_view(s));
}

template<class Text, class Pattern>
inline auto kmp_search(const Text &text, const Pattern &pattern)
    -> decltype(text.size(), pattern.size(), vector<int>()) {
    int n = kmp_detail::length(text.size()), m = kmp_detail::length(pattern.size());
    if (!m) return kmp_detail::positions(size_t(n) + 1);
    if (n < m) return {};
    if constexpr ((kmp_detail::bytes<Text> && kmp_detail::bytes<Pattern>)
        || (is_same_v<Text, Pattern> && kmp_detail::integers<Text>)) {
        if (n >= 64 && equal(text.begin() + 1, text.end(), text.begin())) {
            if (equal(pattern.begin(), pattern.end(), text.begin()))
                return kmp_detail::positions(n - m + 1);
            return {};
        }
    }
    vector<int> res;
    if constexpr (kmp_detail::bytes<Text> && kmp_detail::bytes<Pattern>) {
        if (m > 1 && n - m < 1024 && text[0] == pattern[0] && text[1] == pattern[1]) res.reserve(n - m + 1);
        if (m > 1 && n - m < 63) {
            for (int i = 0; i <= n - m; ++i) {
                if (text[i] == pattern[0] && text[i + m - 1] == pattern[m - 1]
                    && !char_traits<char>::compare(text.data() + i + 1, pattern.data() + 1, m - 2))
                    res.push_back(i);
            }
            return res;
        }
        int start = 0;
        if (n - m >= 63) {
            start = kmp_detail::filter(text.data(), n, pattern.data(), m, [&](int p) { res.push_back(p); });
            if (start > n - m) return res;
        }
        if (m == 1) {
            if (n >= 32) res.reserve(count(text.begin(), text.end(), pattern[0]));
            for (int i = 0; i < n; ++i) if (text[i] == pattern[0]) res.push_back(i);
            return res;
        }
        auto t = kmp_detail::failure(pattern);
        kmp_detail::search(text, pattern, t, 0, [&](size_t end) { res.push_back(int(end) - m); }, start);
    } else {
        auto t = kmp_detail::failure(pattern);
        for (int i = 0, j = 0; i < n;) {
            while (j >= 0 && !(text[i] == pattern[j])) j = t[j];
            ++i;
            ++j;
            if (j == m) {
                res.emplace_back(i - j);
                j = t[m];
            }
        }
    }
    return res;
}

inline vector<int> kmp_search(string_view text, string_view pattern) {
    return kmp_search<string_view, string_view>(text, pattern);
}

template<class T = char>
class KMPMatcher {
    vector<T> pattern;
    vector<int> table;
    int matched = 0;
    long long position = 0;
    bool announced = false;

    static vector<T> convert(string_view input) {
        kmp_detail::length(input.size());
        if (input.empty()) return {};
        return vector<T>(input.begin(), input.end());
    }

    template<class Emit>
    void scan_chunk(string_view chunk, Emit &emit) {
        long long start = position;
        auto on_end = [&](size_t end) {
            matched = table.back();
            position = start + (long long)end;
            emit(position - (long long)pattern.size());
        };
        if (table.back() == int(pattern.size()) - 1 && pattern.size() <= chunk.size()
            && chunk.front() == pattern[0] && equal(chunk.begin() + 1, chunk.end(), chunk.begin())) {
            for (size_t i = pattern.size() - 1 - matched; i < chunk.size(); ++i) on_end(i + 1);
            return;
        }
        size_t i = 0;
        int prefix = matched;
        if constexpr (is_same_v<T, char>) {
            if (chunk.size() >= 128 && chunk.size() <= size_t(numeric_limits<int>::max())
                && pattern.size() <= chunk.size() / 2) {
                int m = int(pattern.size());
                size_t resume = matched ? m - 1 : 0;
                if (matched) prefix = kmp_detail::search(chunk.substr(0, m - 1), pattern, table, matched, on_end);
                i = kmp_detail::filter(chunk.data(), int(chunk.size()), pattern.data(), m, [&](int p) { on_end(p + m); });
                if (i) prefix = 0;
                else i = resume;
            }
        }
        matched = kmp_detail::search(chunk, pattern, table, prefix, on_end, i);
        position = start + (long long)chunk.size();
    }

public:
    explicit KMPMatcher(vector<T> input) : pattern(std::move(input)), table(kmp_detail::failure(pattern)) {}

    explicit KMPMatcher(string_view input) : KMPMatcher(convert(input)) {}

    void reset() {
        matched = 0;
        position = 0;
        announced = false;
    }

    template<class Iterator, class Emit>
    void scan(Iterator first, Iterator last, Emit &&emit) {
        if (pattern.empty()) {
            if (!announced) {
                announced = true;
                emit(position);
            }
            for (; first != last; ++first) {
                assert(position < numeric_limits<long long>::max());
                emit(++position);
            }
            return;
        }
        int j = matched, m = int(pattern.size());
        long long pos = position;
        for (; first != last; ++first) {
            assert(pos < numeric_limits<long long>::max());
            while (j >= 0 && !(*first == pattern[j])) j = table[j];
            ++pos;
            if (++j == m) {
                matched = j = table[m];
                position = pos;
                emit(pos - m);
            }
        }
        matched = j;
        position = pos;
    }

    template<class Emit>
    void scan(string_view chunk, Emit &&emit) {
        assert(chunk.size() <= (unsigned long long)(numeric_limits<long long>::max() - position));
        if (chunk.size() < 64 || pattern.empty()) return scan(chunk.begin(), chunk.end(), emit);
        scan_chunk(chunk, emit);
    }

    template<class Emit>
    void scan(const vector<T> &chunk, Emit &&emit) {
        scan(chunk.begin(), chunk.end(), emit);
    }
};

KMPMatcher(string_view) -> KMPMatcher<char>;

#endif

/**
 * @brief KMP法
 */
