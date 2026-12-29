#ifndef FIRIEXP_LIBRARY_UTIL_INTERNAL_SIMD_CPP
#define FIRIEXP_LIBRARY_UTIL_INTERNAL_SIMD_CPP

#if !defined(FIRIEXP_DISABLE_SIMD) && defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#define FIRIEXP_HAS_X86_SIMD 1
#define FIRIEXP_SIMD_HAS_AVX2() ([]() { static const bool ok = __builtin_cpu_supports("avx2"); return ok; }())
#define FIRIEXP_SIMD_HAS_POPCNT() ([]() { static const bool ok = __builtin_cpu_supports("popcnt"); return ok; }())
#define FIRIEXP_SIMD_HAS_BMI2() ([]() { static const bool ok = __builtin_cpu_supports("bmi2"); return ok; }())
#else
#define FIRIEXP_HAS_X86_SIMD 0
#define FIRIEXP_SIMD_HAS_AVX2() false
#define FIRIEXP_SIMD_HAS_POPCNT() false
#define FIRIEXP_SIMD_HAS_BMI2() false
#endif

#endif

/**
 * @brief SIMD 判定と無効化ガード
 */
