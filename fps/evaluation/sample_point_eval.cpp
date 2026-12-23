#ifndef FIRIEXP_LIBRARY_FPS_EVALUATION_SAMPLE_POINT_EVAL_CPP
#define FIRIEXP_LIBRARY_FPS_EVALUATION_SAMPLE_POINT_EVAL_CPP

#ifndef FIRIEXP_LIBRARY_MINT_ALIAS_DEFINED
#include "../../math/modular/modint.cpp"
#endif

template <class Mint>
Mint sample_point_eval(const vector<Mint>& ys, Mint x) {
    int n = ys.size();
    if (n == 0) return Mint(0);
    assert(ys.size() <= Mint::get_mod());
    if (x.val < ys.size()) return ys[x.val];
    Mint weight = 1, result = ys[0], fact = 1;
    for (int i = 1; i < n; ++i) {
        weight *= Mint::raw(n - i) * Mint::raw(x.val - i + 1);
        Mint scale = Mint::raw(i) * Mint::raw(x.val - i);
        result = weight * ys[i] - scale * result;
        fact *= Mint::raw(i);
    }
    return result / (fact * fact);
}

#endif

/**
 * @brief 連続標本点からの1点評価
 */
