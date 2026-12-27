#ifndef FIRIEXP_LIBRARY_UTIL_INTERNAL_SSE2_CPP
#define FIRIEXP_LIBRARY_UTIL_INTERNAL_SSE2_CPP

#if !defined(FIRIEXP_DISABLE_SIMD) && defined(__x86_64__) && defined(__SSE2__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#define FIRIEXP_HAS_SSE2 1
#else
#define FIRIEXP_HAS_SSE2 0
#endif

#endif

/**
 * @brief SSE2 の有効化判定
 */
