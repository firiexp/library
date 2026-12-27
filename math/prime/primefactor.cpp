#ifndef FIRIEXP_LIBRARY_MATH_PRIME_PRIMEFACTOR_CPP
#define FIRIEXP_LIBRARY_MATH_PRIME_PRIMEFACTOR_CPP

namespace primefactor_trial_detail {

template<typename T>
vector<T> get_odd_primes(uint n){
    vector<bool> is_prime(n+1, true);
    vector<T> prime;
    for (uint i = 3; i <= n; i += 2) {
        if(is_prime[i]) prime.emplace_back(i);
        for (auto &&j : prime){
            if(i*j.val > n) break;
            is_prime[i*j.val] = false;
            if(j.divide(i)) break;
        }
    }
    return prime;
}

template<typename T>
const auto &odd_primes() {
    static const auto table = get_odd_primes<T>(46340);
    return table;
}

}

#include "exact_div.cpp"

template<class T>
vector<T> prime_factor_trial(T n) {
    static_assert(std::numeric_limits<T>::is_integer);
    if constexpr (std::is_signed_v<T>) assert(n >= 1 && n <= std::numeric_limits<int>::max());
    else assert(n >= 1 && n <= static_cast<unsigned>(std::numeric_limits<int>::max()));
    vector<T> res;
    uint remaining = static_cast<uint>(n);
    while (remaining % 2 == 0) {
        res.emplace_back(2);
        remaining /= 2;
    }
    if (remaining == 1) return res;
    const auto &primes = primefactor_trial_detail::odd_primes<ExactDiv<uint>>();
    const auto end = std::upper_bound(primes.begin(), primes.end(), remaining,
        [](uint value, const auto &p) { return value < p.val * p.val; });
    for (auto p = primes.begin(); p != end; ++p) {
        while (p->divide(remaining)) {
            res.emplace_back(p->val);
            remaining /= p->val;
            if (remaining == 1) return res;
        }
    }
    res.emplace_back(remaining);
    return res;
}

#endif

/**
 * @brief 素因数分解(試し割り)
 */
