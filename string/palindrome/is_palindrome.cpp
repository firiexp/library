#ifndef FIRIEXP_LIBRARY_STRING_PALINDROME_IS_PALINDROME_CPP
#define FIRIEXP_LIBRARY_STRING_PALINDROME_IS_PALINDROME_CPP

namespace is_palindrome_detail {

template<class Sequence, class Match>
bool check(const Sequence& s, Match match) {
    const std::size_t n = s.size();
    for (std::size_t i = 0; i < n / 2; ++i) {
        if (!match(s[i], s[n - 1 - i])) return false;
    }
    return true;
}

}

inline bool is_palindrome(std::string_view s) {
    return is_palindrome_detail::check(s, std::equal_to<>{});
}

template<class T>
bool is_palindrome(const std::vector<T>& s) {
    return is_palindrome_detail::check(s, std::equal_to<>{});
}

inline bool is_palindrome(std::string_view s, char wildcard) {
    return is_palindrome_detail::check(s, [wildcard](char a, char b) {
        return a == b || a == wildcard || b == wildcard;
    });
}

#endif

/**
 * @brief 回文判定
 */
