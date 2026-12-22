#ifndef FIRIEXP_LIBRARY_STRING_ROLLING_HASH_ROLLING_HASH_CPP
#define FIRIEXP_LIBRARY_STRING_ROLLING_HASH_ROLLING_HASH_CPP

#include "../../util/basic/xorshift.cpp"
#include "rolling_hash_common.cpp"

namespace rolling_hash_detail {
inline xor_shift rd;

template<int M>
struct ModArithmetic {
    static_assert(M > 2);
    using Value = long long;
    static constexpr int mod = M;
    static Value base() { return rd.rand(2, M - 1); }
    static Value reduce(uint64_t x) { return x % M; }
    static Value append(Value a, Value b, Value c) { return reduce(uint64_t(a) * b + c); }
    static Value subtract(Value a, Value b, Value power) {
        Value res = a + M - b * power % M;
        return res >= M ? res - M : res;
    }
};
}

template<int M>
using RollingHash = rolling_hash_detail::BasicRollingHash<rolling_hash_detail::ModArithmetic<M>>;

/**
 * @brief ローリングハッシュ
 */

#endif
