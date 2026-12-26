#ifndef FIRIEXP_LIBRARY_FPS_INTERNAL_NTT_BASE_CPP
#define FIRIEXP_LIBRARY_FPS_INTERNAL_NTT_BASE_CPP

#include "../../math/internal/ntt_radix4.cpp"
#include "../../math/modular/modint_base.cpp"

constexpr int ntt_mod = 998244353, ntt_root = 3;
#ifndef FIRIEXP_LIBRARY_MINT_ALIAS_DEFINED
using mint = modint<ntt_mod>;
#define FIRIEXP_LIBRARY_MINT_ALIAS_DEFINED
#else
static_assert(mint::get_mod() == ntt_mod, "NTT requires mint with MOD = 998244353");
#endif

using NTT = NttPlan<ntt_mod, ntt_root, mint>;
inline NTT ntt;

inline void ntt_ifft(vector<mint>& a) {
    ntt.transform(a, 1);
    mint iz = ntt.inv_size((int)a.size());
    for (auto& x : a) x *= iz;
}

inline mint ntt_inv_size(int n) { return ntt.inv_size(n); }

#endif

/**
 * @brief 998244353 上の NTT
 */
