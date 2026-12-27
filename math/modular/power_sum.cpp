#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_POWER_SUM_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_POWER_SUM_CPP

#include "powk_all.cpp"
#include "../../fps/evaluation/sample_point_eval.cpp"

inline mint power_sum(ll n, int k) {
    assert(n >= 0 && k >= 0 && 1LL + k < mint::get_mod());
    mint x(n);
    if (k == 0 || x.val == 0) return x;
    int last = min(int(x.val), k + 1);
    auto sums = powk_all(last, k);
    for (int i = 1; i <= last; ++i) sums[i] += sums[i - 1];
    return sample_point_eval(sums, x);
}

#endif

/**
 * @brief 素数 mod 上での k 乗和
 */
