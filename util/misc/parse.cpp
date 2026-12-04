#ifndef FIRIEXP_LIBRARY_UTIL_MISC_PARSE_CPP
#define FIRIEXP_LIBRARY_UTIL_MISC_PARSE_CPP

namespace parse_detail {

inline long long expr(string_view& input);

inline long long factor(string_view& input) {
    bool negative = false;
    while (input.front() == '+' || input.front() == '-') {
        if (input.front() == '-') negative = !negative;
        input.remove_prefix(1);
    }
    if (input.front() == '(') {
        input.remove_prefix(1);
        long long value = expr(input);
        input.remove_prefix(1);
        return negative ? -value : value;
    }
    long long value = 0;
    do {
        value = value * 10 - (input.front() - '0');
        input.remove_prefix(1);
    } while (!input.empty() && '0' <= input.front() && input.front() <= '9');
    return negative ? value : -value;
}

inline long long muldiv(string_view& input) {
    long long value = factor(input);
    while (!input.empty() && (input.front() == '*' || input.front() == '/')) {
        char op = input.front();
        input.remove_prefix(1);
        long long rhs = factor(input);
        if (op == '*') value *= rhs;
        else value /= rhs;
    }
    return value;
}

inline long long expr(string_view& input) {
    long long value = muldiv(input);
    while (!input.empty() && (input.front() == '+' || input.front() == '-')) {
        char op = input.front();
        input.remove_prefix(1);
        long long rhs = muldiv(input);
        if (op == '+') value += rhs;
        else value -= rhs;
    }
    return value;
}

}

inline long long parse_expression(string_view s) {
    return parse_detail::expr(s);
}

#endif

/**
 * @brief 式パーサ(Parse)
 */
