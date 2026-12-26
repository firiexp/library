#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_DISCRETE_LOGARITHM_TABLE_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_DISCRETE_LOGARITHM_TABLE_CPP

#include "../prime/primefactor_ll.cpp"
#include "../../util/internal/simd.cpp"

#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>
#endif

namespace discrete_logarithm_table_detail {

using u32 = std::uint32_t;
using u64 = std::uint64_t;
using i64 = long long;
using i128 = __int128_t;
using u128 = __uint128_t;

inline void prefetch_read(const void *p) {
#if defined(__GNUC__) || defined(__clang__)
    __builtin_prefetch(p, 0, 3);
#else
    (void)p;
#endif
}

inline void prefetch_write_l3(const void *p) {
#if defined(__GNUC__) || defined(__clang__)
    __builtin_prefetch(p, 1, 3);
#else
    (void)p;
#endif
}

inline void prefetch_write_nta(const void *p) {
#if defined(__GNUC__) || defined(__clang__)
    __builtin_prefetch(p, 1, 0);
#else
    (void)p;
#endif
}

inline u64 hash_u32(u32 x) { return (u64)x * 0x9e3779b97f4a7c15ULL; }

inline u64 hash_u64(u64 x) {
    x ^= x >> 30;
    x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27;
    x *= 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

inline u64 bloom_mask4(u64 h) {
    return (1ULL << (h & 63)) | (1ULL << ((h >> 6) & 63)) |
           (1ULL << ((h >> 12) & 63)) | (1ULL << ((h >> 18) & 63));
}

inline i64 inverse_ll(i64 a, i64 mod) {
    i64 b = mod;
    i128 u = 1, v = 0;
    while (b) {
        i64 q = a / b, next = a % b;
        a = b;
        b = next;
        i128 coeff = u - (i128)q * v;
        u = v;
        v = coeff;
    }
    if (u < 0) u += mod;
    return (i64)u;
}

template<class Mul>
inline typename Mul::Val pow_mul(const Mul &M, typename Mul::Val a, u64 e) {
    if (e == 0) return M.one;
    while ((e & 1) == 0) {
        a = M.mul(a, a);
        e >>= 1;
    }
    typename Mul::Val r = a;
    while (e >>= 1) {
        a = M.mul(a, a);
        if (e & 1) r = M.mul(r, a);
    }
    return r;
}

struct Mont32 {
    using Val = u32;
    static constexpr bool is_mont32 = true;
    u32 mod = 1, inv = 0, r2 = 0, one = 0;

    void init(u64 m) {
        mod = (u32)m;
        u32 iv = mod;
        for (int i = 0; i < 4; ++i) iv *= 2U - iv * mod;
        inv = 0U - iv;
        u64 r = (1ULL << 32) % mod;
        r2 = (u32)((r * r) % mod);
        one = (u32)r;
    }

    inline u32 reduce(u64 t) const {
        u32 u = (u32)t * inv;
        u32 res = (u32)((t + (u64)u * mod) >> 32);
        return res >= mod ? res - mod : res;
    }

    inline u32 mul(u32 a, u32 b) const { return reduce((u64)a * b); }
    inline u32 to(u64 a) const { return mul((u32)a, r2); }
    inline u32 pow(u32 a, u64 e) const { return pow_mul(*this, a, e); }
};

struct Barrett32 {
    using Val = u32;
    static constexpr bool is_mont32 = false;
    u32 mod = 1, one = 1;
    u64 im = 0;

    void init(u64 m) {
        mod = (u32)m;
        im = ~0ULL / mod + 1;
        one = 1;
    }

    inline u32 mul(u32 a, u32 b) const {
        u64 z = (u64)a * b;
        u64 x = (u64)(((u128)z * im) >> 64);
        u64 v = z - x * mod;
        if (mod <= v) v += mod;
        return (u32)v;
    }

    inline u32 to(u64 a) const { return (u32)a; }
    inline u32 pow(u32 a, u64 e) const { return pow_mul(*this, a, e); }
};

struct Mul64 {
    using Val = u64;
    static constexpr bool is_mont32 = false;
    u64 mod = 1, inv = 0, r2 = 0, one = 1;
    bool use_mont = false;

    void init(u64 m) {
        mod = m;
        use_mont = (m & 1) != 0;
        if (use_mont) {
            inv = m;
            for (int i = 0; i < 5; ++i) inv *= 2 - inv * m;
            r2 = (u64)((u128(0) - m) % m);
            one = reduce((u128)r2);
        } else {
            one = 1;
        }
    }

    inline u64 reduce(u128 x) const {
        u64 y = (u64)(x >> 64) - (u64)((u128((u64)x * inv) * mod) >> 64);
        return (i64)y < 0 ? y + mod : y;
    }

    inline u64 mul(u64 a, u64 b) const {
        return use_mont ? reduce((u128)a * b) : (u64)((u128)a * b % mod);
    }

    inline u64 to(u64 a) const { return use_mont ? reduce((u128)a * r2) : a; }
    inline u64 pow(u64 a, u64 e) const { return pow_mul(*this, a, e); }
};

#if FIRIEXP_HAS_X86_SIMD
__attribute__((target("avx2")))
inline __m256i mont_mul_avx2_4(__m256i a, __m256i b, __m256i vmod, __m256i vinv) {
    __m256i t = _mm256_mul_epu32(a, b);
    __m256i u = _mm256_mul_epu32(t, vinv);
    __m256i um = _mm256_mul_epu32(u, vmod);
    __m256i hi = _mm256_srli_epi64(_mm256_add_epi64(t, um), 32);
    return _mm256_min_epu32(hi, _mm256_sub_epi32(hi, vmod));
}
#endif

template<class Mul>
struct Stage {
    using Val = typename Mul::Val;
    static constexpr u32 kBlk = 4096;

    struct WideEntry {
        Val key;
        u64 exp_plus_1;
    };

    u64 order = 1, width = 1, num_giants = 1;
    Val base_m = 0, g_m = 0, g_w_m = 0, gq_m = 0, inv_base_m = 0, inv_w_m = 0;
    bool is_small = false, use_table4 = false, pair2_mode = false, use_avx2 = false;
    u64 table_mask = 0;
    int table_shift = 0;
    u32 bloom_mask = 0;

    std::vector<Val> small_vals, verify_lo, verify_hi, giant_pow_tab, inv_lo, inv_hi, inv_giant;
    std::vector<u32> table4;
    std::vector<WideEntry> table_wide;
    std::vector<u64> bloom;
    Val step_inv[16]{}, step_inv_16 = 0, step_inv_1 = 0;

    static inline u64 hash_val(Val v) {
        if constexpr (sizeof(Val) == 4) return hash_u32(v);
        else return hash_u64(v);
    }

    void init_pow_tables(const Mul &M, Val b, u64 w, std::vector<Val> &lo, std::vector<Val> &hi) {
        u32 lo_sz = (u32)std::min<u64>(w, kBlk);
        lo.resize(lo_sz);
        lo[0] = M.one;
        for (u32 i = 1; i < lo_sz; ++i) lo[i] = M.mul(lo[i - 1], b);
        u32 hi_sz = (u32)((w + kBlk - 1) / kBlk);
        hi.resize(hi_sz);
        hi[0] = M.one;
        if (hi_sz > 1) {
            Val blk = M.mul(lo[kBlk - 1], b);
            for (u32 i = 1; i < hi_sz; ++i) hi[i] = M.mul(hi[i - 1], blk);
        }
    }

    void init(const Mul &M, u64 ord, u64 req_width, Val h_m, bool need_inv, Val inv_b_m,
              bool is_pair2, Val orig_g_m, Val orig_gq_m) {
        order = ord;
        width = std::max<u64>(1, std::min(req_width, order));
        num_giants = (order + width - 1) / width;
        base_m = h_m;
        pair2_mode = is_pair2;
        g_m = orig_g_m;
        gq_m = orig_gq_m;

        if (order <= 16 && !pair2_mode) {
            is_small = true;
            small_vals.resize((std::size_t)order);
            small_vals[0] = M.one;
            for (std::size_t i = 1; i < small_vals.size(); ++i) small_vals[i] = M.mul(small_vals[i - 1], base_m);
            if (need_inv) {
                inv_base_m = inv_b_m;
                inv_lo.resize((std::size_t)order);
                inv_lo[0] = M.one;
                for (std::size_t i = 1; i < inv_lo.size(); ++i) inv_lo[i] = M.mul(inv_lo[i - 1], inv_base_m);
            }
            return;
        }

        if (pair2_mode) {
            g_w_m = M.pow(g_m, width);
            if (num_giants <= 4096) {
                giant_pow_tab.resize((std::size_t)num_giants);
                giant_pow_tab[0] = M.one;
                for (std::size_t i = 1; i < giant_pow_tab.size(); ++i) giant_pow_tab[i] = M.mul(giant_pow_tab[i - 1], g_w_m);
            }
        }

        if (need_inv) {
            inv_base_m = inv_b_m;
            if (width < (1ULL << 24)) init_pow_tables(M, inv_base_m, width, inv_lo, inv_hi);
            if (num_giants > 1) {
                inv_w_m = M.pow(inv_base_m, width);
                if (num_giants <= 4096) {
                    inv_giant.resize((std::size_t)num_giants);
                    inv_giant[0] = M.one;
                    for (std::size_t i = 1; i < inv_giant.size(); ++i) inv_giant[i] = M.mul(inv_giant[i - 1], inv_w_m);
                }
            }
        }

        use_table4 = (sizeof(Val) == 4 && width < (1ULL << 24));
        int cap_bits = 4;
        u64 min_cap = width + (width >> 1) + 1;
        while ((1ULL << cap_bits) < min_cap) ++cap_bits;
        u64 cap = 1ULL << cap_bits;
        table_mask = cap - 1;
        table_shift = 64 - cap_bits;

        if (num_giants > 1) {
            u64 bwords = 64;
            while (bwords * 4 < width && bwords < (1ULL << 21)) bwords <<= 1;
            bloom_mask = (u32)(bwords - 1);
            bloom.assign((std::size_t)bwords, 0);
            step_inv_1 = M.pow(base_m, order - width);
            step_inv[0] = M.one;
            for (int i = 1; i < 16; ++i) step_inv[i] = M.mul(step_inv[i - 1], step_inv_1);
            step_inv_16 = M.mul(step_inv[15], step_inv_1);
        }

        if (use_table4) {
            init_pow_tables(M, pair2_mode ? g_m : base_m, width, verify_lo, verify_hi);
            table4.assign((std::size_t)cap, 0);
            build_table4(M);
        } else {
            table_wide.assign((std::size_t)cap, WideEntry{0, 0});
            build_table_wide(M);
        }

#if FIRIEXP_HAS_X86_SIMD
        use_avx2 = Mul::is_mont32 && use_table4 && num_giants >= 16 && FIRIEXP_SIMD_HAS_AVX2();
#endif
    }

    void build_table4(const Mul &M) {
        const bool use_bloom = (num_giants > 1);
        const u32 tmask = (u32)table_mask;
        if (width <= 256) {
            Val cur = M.one;
            for (u32 e = 0; e < (u32)width; ++e) {
                u64 h = hash_val(cur);
                if (use_bloom) bloom[(u32)(h >> 32) & bloom_mask] |= bloom_mask4(h);
                u32 s = (u32)(h >> table_shift);
                while (table4[s] != 0) s = (s + 1) & tmask;
                table4[s] = ((u32)((h >> 32) & 0xFFU) << 24) | (e + 1);
                cur = M.mul(cur, base_m);
            }
            return;
        }

        constexpr int kChains = 8, kBuf = 64;
        u32 chunk = (u32)((width + kChains - 1) / kChains);
        Val cur[kChains];
        cur[0] = M.one;
        Val step_chunk = M.pow(base_m, chunk);
        for (int c = 1; c < kChains; ++c) cur[c] = M.mul(cur[c - 1], step_chunk);

        u64 b_m[kBuf];
        u32 b_slot[kBuf], b_bi[kBuf], b_val[kBuf];
        int bi = 0;

        auto flush = [&](int cnt) {
            for (int i = 0; i < cnt; ++i) {
                if (use_bloom) bloom[b_bi[i]] |= b_m[i];
                u32 s = b_slot[i];
                while (table4[s] != 0) s = (s + 1) & tmask;
                table4[s] = b_val[i];
            }
        };

        for (u32 step = 0; step < chunk; ++step) {
            for (int c = 0; c < kChains; ++c) {
                u32 e = (u32)c * chunk + step;
                if (e >= (u32)width) continue;
                Val v = cur[c];
                cur[c] = M.mul(v, base_m);
                u64 h = hash_val(v);
                u32 s = (u32)(h >> table_shift);
                if (use_bloom) {
                    u32 bidx = (u32)(h >> 32) & bloom_mask;
                    prefetch_write_l3(&bloom[bidx]);
                    b_m[bi] = bloom_mask4(h);
                    b_bi[bi] = bidx;
                }
                prefetch_write_nta(&table4[s]);
                b_slot[bi] = s;
                b_val[bi] = ((u32)((h >> 32) & 0xFFU) << 24) | (e + 1);
                if (++bi == kBuf) {
                    flush(kBuf);
                    bi = 0;
                }
            }
        }
        if (bi) flush(bi);
    }

    void build_table_wide(const Mul &M) {
        const bool use_bloom = (num_giants > 1);
        Val cur = M.one;
        for (u64 e = 0; e < width; ++e) {
            u64 h = hash_val(cur);
            if (use_bloom) bloom[(u32)(h >> 32) & bloom_mask] |= bloom_mask4(h);
            u64 s = h >> table_shift;
            while (table_wide[(std::size_t)s].exp_plus_1 != 0) s = (s + 1) & table_mask;
            table_wide[(std::size_t)s] = WideEntry{cur, e + 1};
            cur = M.mul(cur, base_m);
        }
    }

    inline Val pow_inv(const Mul &M, u64 k) const {
        if (is_small) return inv_lo[(std::size_t)k];
        if (inv_lo.empty()) return M.pow(inv_base_m, k);
        if (num_giants == 1) {
            u32 e = (u32)k;
            return M.mul(inv_lo[e & (kBlk - 1)], inv_hi[e >> 12]);
        }
        u64 gi = k / width;
        u32 e = (u32)(k - gi * width);
        Val be = M.mul(inv_lo[e & (kBlk - 1)], inv_hi[e >> 12]);
        Val gp = gi < inv_giant.size() ? inv_giant[(std::size_t)gi] : M.pow(inv_w_m, gi);
        return M.mul(be, gp);
    }

    inline i64 check_hit_table4(const Mul &M, Val v, u64 h, u64 giant_idx, Val orig_y_m) const {
        const u32 tmask = (u32)table_mask;
        u32 s = (u32)(h >> table_shift);
        u32 tag = (u32)((h >> 32) & 0xFFU);
        while (true) {
            u32 entry = table4[s];
            if (entry == 0) return -1;
            if ((entry >> 24) == tag) {
                u32 e = (entry & 0xFFFFFFU) - 1;
                Val pe = M.mul(verify_lo[e & (kBlk - 1)], verify_hi[e >> 12]);
                if (pair2_mode) {
                    if (M.mul(pe, pe) == v) {
                        u64 r = giant_idx * width + e;
                        if (r >= order) return -1;
                        Val gp = giant_idx < giant_pow_tab.size()
                                     ? giant_pow_tab[(std::size_t)giant_idx]
                                     : M.pow(g_w_m, giant_idx);
                        Val gr = M.mul(pe, gp);
                        if (gr == orig_y_m) return (i64)r;
                        if (M.mul(gr, gq_m) == orig_y_m) return (i64)(r + order);
                        return -2;
                    }
                } else if (pe == v) {
                    u64 r = giant_idx * width + e;
                    return r < order ? (i64)r : -1;
                }
            }
            s = (s + 1) & tmask;
        }
    }

    inline i64 check_hit_wide(const Mul &M, Val v, u64 h, u64 giant_idx, Val orig_y_m) const {
        u64 s = h >> table_shift;
        while (true) {
            const WideEntry &entry = table_wide[(std::size_t)s];
            if (entry.exp_plus_1 == 0) return -1;
            if (entry.key == v) {
                u64 r = giant_idx * width + (entry.exp_plus_1 - 1);
                if (r >= order) return -1;
                if (!pair2_mode) return (i64)r;
                Val gr = M.pow(g_m, r);
                if (gr == orig_y_m) return (i64)r;
                if (M.mul(gr, gq_m) == orig_y_m) return (i64)(r + order);
                return -2;
            }
            s = (s + 1) & table_mask;
        }
    }

    inline i64 check_hit(const Mul &M, Val v, u64 h, u64 giant_idx, Val orig_y_m) const {
        return use_table4 ? check_hit_table4(M, v, h, giant_idx, orig_y_m)
                          : check_hit_wide(M, v, h, giant_idx, orig_y_m);
    }

#if FIRIEXP_HAS_X86_SIMD
    template<class M2 = Mul, std::enable_if_t<M2::is_mont32, int> = 0>
    __attribute__((target("avx2")))
    i64 find_bsgs_avx2(const Mul &M, u32 target, u32 orig_y_m) const {
        __m256i vmod = _mm256_set1_epi64x(M.mod);
        __m256i vinv = _mm256_set1_epi64x(M.inv);
        __m256i vtgt = _mm256_set1_epi64x(target);
        __m256i vstepK = _mm256_set1_epi64x(step_inv_16);
        __m256i vc[4];
        u32 cur[16], ncur[16], bi[16], nbi[16];
        u64 hs[16], nhs[16];
        const u32 tmask = (u32)table_mask;

        for (int g = 0; g < 4; ++g) {
            int idx = g * 4;
            __m256i vs = _mm256_set_epi64x(step_inv[idx + 3], step_inv[idx + 2],
                                           step_inv[idx + 1], step_inv[idx]);
            vc[g] = mont_mul_avx2_4(vtgt, vs, vmod, vinv);
            u64 tmp[4];
            _mm256_storeu_si256((__m256i *)tmp, vc[g]);
            for (int j = 0; j < 4; ++j) {
                u32 v = (u32)tmp[j];
                u64 h = hash_u32(v);
                u32 b = (u32)(h >> 32) & bloom_mask;
                prefetch_read(&bloom[b]);
                cur[idx + j] = v;
                hs[idx + j] = h;
                bi[idx + j] = b;
            }
        }

        for (u64 base = 0; base < num_giants; base += 16) {
            u64 lim = std::min<u64>(16, num_giants - base);
            bool has_next = (base + 16 < num_giants);
            if (has_next) {
                for (int g = 0; g < 4; ++g) {
                    vc[g] = mont_mul_avx2_4(vc[g], vstepK, vmod, vinv);
                    u64 tmp[4];
                    _mm256_storeu_si256((__m256i *)tmp, vc[g]);
                    for (int j = 0; j < 4; ++j) {
                        int idx = g * 4 + j;
                        u32 v = (u32)tmp[j];
                        u64 h = hash_u32(v);
                        u32 b = (u32)(h >> 32) & bloom_mask;
                        prefetch_read(&bloom[b]);
                        ncur[idx] = v;
                        nhs[idx] = h;
                        nbi[idx] = b;
                    }
                }
            }
            for (u64 j = 0; j < lim; ++j) {
                u64 m = bloom_mask4(hs[j]);
                if ((bloom[bi[j]] & m) == m) {
                    u32 v = cur[j];
                    u64 h = hs[j], giant_idx = base + j;
                    u32 s = (u32)(h >> table_shift), tag = (u32)((h >> 32) & 0xFFU);
                    while (true) {
                        u32 entry = table4[s];
                        if (entry == 0) break;
                        if ((entry >> 24) == tag) {
                            u32 e = (entry & 0xFFFFFFU) - 1;
                            u32 pe = M.mul(verify_lo[e & (kBlk - 1)], verify_hi[e >> 12]);
                            if (pair2_mode) {
                                if (M.mul(pe, pe) == v) {
                                    u64 r = giant_idx * width + e;
                                    if (r >= order) break;
                                    u32 gp = giant_idx < giant_pow_tab.size()
                                                 ? giant_pow_tab[(std::size_t)giant_idx]
                                                 : M.pow(g_w_m, giant_idx);
                                    u32 gr = M.mul(pe, gp);
                                    if (gr == orig_y_m) return (i64)r;
                                    if (M.mul(gr, gq_m) == orig_y_m) return (i64)(r + order);
                                    return -1;
                                }
                            } else if (pe == v) {
                                u64 r = giant_idx * width + e;
                                if (r < order) return (i64)r;
                                break;
                            }
                        }
                        s = (s + 1) & tmask;
                    }
                }
            }
            if (has_next) {
                for (int j = 0; j < 16; ++j) {
                    cur[j] = ncur[j];
                    hs[j] = nhs[j];
                    bi[j] = nbi[j];
                }
            }
        }
        return -1;
    }
#endif

    i64 find(const Mul &M, Val target, Val orig_y_m = 0) const {
        if (is_small) {
            for (std::size_t i = 0; i < small_vals.size(); ++i) {
                if (small_vals[i] == target) return (i64)i;
            }
            return -1;
        }
        if (num_giants == 1) {
            i64 ans = check_hit(M, target, hash_val(target), 0, orig_y_m);
            return ans >= 0 ? ans : -1;
        }
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (Mul::is_mont32) {
            if (use_avx2) return find_bsgs_avx2(M, target, orig_y_m);
        }
#endif
        if (num_giants < 8) {
            Val cur = target;
            for (u64 gi = 0; gi < num_giants; ++gi) {
                u64 h = hash_val(cur);
                u32 b = (u32)(h >> 32) & bloom_mask;
                u64 m = bloom_mask4(h);
                if ((bloom[b] & m) == m) {
                    i64 ans = check_hit(M, cur, h, gi, orig_y_m);
                    if (ans != -1) return ans >= 0 ? ans : -1;
                }
                cur = M.mul(cur, step_inv_1);
            }
            return -1;
        }

        Val cur[16], ncur[16];
        u64 hs[16], nhs[16];
        u32 bi[16], nbi[16];
        u64 init_k = std::min<u64>(16, num_giants);
        for (u64 j = 0; j < init_k; ++j) {
            Val v = M.mul(target, step_inv[j]);
            u64 h = hash_val(v);
            u32 b = (u32)(h >> 32) & bloom_mask;
            prefetch_read(&bloom[b]);
            cur[j] = v;
            hs[j] = h;
            bi[j] = b;
        }
        for (u64 base = 0; base < num_giants; base += 16) {
            u64 lim = std::min<u64>(16, num_giants - base);
            bool has_next = (base + 16 < num_giants);
            u64 nlim = has_next ? std::min<u64>(16, num_giants - (base + 16)) : 0;
            for (u64 j = 0; j < nlim; ++j) {
                Val v = M.mul(cur[j], step_inv_16);
                u64 h = hash_val(v);
                u32 b = (u32)(h >> 32) & bloom_mask;
                prefetch_read(&bloom[b]);
                ncur[j] = v;
                nhs[j] = h;
                nbi[j] = b;
            }
            for (u64 j = 0; j < lim; ++j) {
                u64 m = bloom_mask4(hs[j]);
                if ((bloom[bi[j]] & m) == m) {
                    i64 ans = check_hit(M, cur[j], hs[j], base + j, orig_y_m);
                    if (ans != -1) return ans >= 0 ? ans : -1;
                }
            }
            for (u64 j = 0; j < nlim; ++j) {
                cur[j] = ncur[j];
                hs[j] = nhs[j];
                bi[j] = nbi[j];
            }
        }
        return -1;
    }
};

inline std::vector<u64> pack_stages(const std::vector<u64> &ord_primes, u64 N, u64 B) {
    if (N <= 4096 || (N <= B && N <= 65536)) return {N};

    std::vector<u64> big_primes, small_primes;
    for (u64 p : ord_primes) {
        if (p > B) big_primes.push_back(p);
        else small_primes.push_back(p);
    }
    std::sort(small_primes.begin(), small_primes.end(), std::greater<u64>());

    const u64 bin_cap = std::min<u64>(B, 65536ULL);
    if (big_primes.empty()) {
        std::vector<u64> bins, medium;
        for (u64 p : small_primes) {
            if (p > bin_cap) {
                medium.push_back(p);
                continue;
            }
            bool placed = false;
            for (u64 &b : bins) {
                if (b <= bin_cap / p) {
                    b *= p;
                    placed = true;
                    break;
                }
            }
            if (!placed) bins.push_back(p);
        }
        for (u64 p : medium) bins.push_back(p);
        std::sort(bins.begin(), bins.end(), std::greater<u64>());
        return bins;
    }

    u64 Q = 1, small_sum = 0;
    for (u64 p : big_primes) Q *= p;
    std::vector<u64> small_bins;
    for (u64 p : small_primes) {
        if (p > bin_cap) {
            if (p <= B / 2 && small_sum + p <= B) {
                small_bins.push_back(p);
                small_sum += p;
            } else {
                Q *= p;
            }
            continue;
        }
        bool placed = false;
        for (u64 &b : small_bins) {
            if (b <= bin_cap / p && small_sum - b + b * p <= B) {
                small_sum = small_sum - b + b * p;
                b *= p;
                placed = true;
                break;
            }
        }
        if (!placed) {
            if (small_sum + p <= B) {
                small_bins.push_back(p);
                small_sum += p;
            } else {
                Q *= p;
            }
        }
    }
    std::sort(small_bins.begin(), small_bins.end(), std::greater<u64>());
    std::vector<u64> res;
    res.reserve(1 + small_bins.size());
    res.push_back(Q);
    for (u64 b : small_bins) res.push_back(b);
    return res;
}

template<class Mul>
struct Solver {
    using Val = typename Mul::Val;
    Mul M;
    bool pair2_mode = false;
    std::vector<Stage<Mul>> stages;
    std::vector<u64> prefix_prod, suffix_prod;

    void init(u64 reduced, u64 base, i64 baby_steps) {
        M.init(reduced);
        Val g_m = M.to(base);

        auto r_pf = prime_factor((i64)reduced);
        std::vector<std::pair<u64, int>> lam_pf;
        for (std::size_t i = 0; i < r_pf.size(); ) {
            u64 p = (u64)r_pf[i];
            int cnt = 0;
            while (i < r_pf.size() && (u64)r_pf[i] == p) {
                ++cnt;
                ++i;
            }
            if (p == 2) {
                if (cnt == 2) lam_pf.push_back({2, 1});
                else if (cnt >= 3) lam_pf.push_back({2, cnt - 2});
            } else {
                if (cnt > 1) lam_pf.push_back({p, cnt - 1});
                auto pm1 = prime_factor((i64)(p - 1));
                for (std::size_t j = 0; j < pm1.size(); ) {
                    u64 q = (u64)pm1[j];
                    int c = 0;
                    while (j < pm1.size() && (u64)pm1[j] == q) {
                        ++c;
                        ++j;
                    }
                    lam_pf.push_back({q, c});
                }
            }
        }
        std::sort(lam_pf.begin(), lam_pf.end());
        std::vector<std::pair<u64, int>> merged;
        for (const auto &kv : lam_pf) {
            if (!merged.empty() && merged.back().first == kv.first) {
                if (kv.second > merged.back().second) merged.back().second = kv.second;
            } else {
                merged.push_back(kv);
            }
        }

        u64 N = 1;
        for (const auto &kv : merged) {
            for (int c = 0; c < kv.second; ++c) N *= kv.first;
        }
        std::vector<u64> ord_primes;
        for (const auto &kv : merged) {
            u64 q = kv.first, q_pow = 1;
            for (int c = 0; c < kv.second; ++c) q_pow *= q;
            u64 tmp = N / q_pow;
            Val cur = M.pow(g_m, tmp);
            while (cur != M.one) {
                cur = M.pow(cur, q);
                tmp *= q;
                ord_primes.push_back(q);
            }
            N = tmp;
        }

        u64 B = baby_steps > 0
                    ? std::min<u64>((u64)baby_steps, N)
                    : std::min<u64>(N, (u64)std::sqrt((long double)N) + 1);
        if (B == 0) B = 1;

        auto stage_sizes = pack_stages(ord_primes, N, B);
        std::size_t m = stage_sizes.size();
        pair2_mode = (m == 2 && stage_sizes[1] == 2 && stage_sizes[0] > 16);

        if (pair2_mode) {
            u64 q = stage_sizes[0];
            stages.resize(1);
            stages[0].init(M, q, B, M.mul(g_m, g_m), false, M.one, true, g_m, M.pow(g_m, q));
            return;
        }

        prefix_prod.resize(m);
        suffix_prod.resize(m);
        prefix_prod[0] = 1;
        for (std::size_t i = 1; i < m; ++i) prefix_prod[i] = prefix_prod[i - 1] * stage_sizes[i - 1];
        suffix_prod[m - 1] = 1;
        for (std::size_t i = m - 1; i > 0; --i) suffix_prod[i - 1] = suffix_prod[i] * stage_sizes[i];

        stages.resize(m);
        for (std::size_t i = 0; i < m; ++i) {
            u64 si = stage_sizes[i];
            bool need_inv = (i + 1 < m);
            Val inv_b = need_inv ? M.pow(g_m, N - prefix_prod[i]) : M.one;
            stages[i].init(M, si, i == 0 ? B : si, M.pow(g_m, N / si), need_inv, inv_b, false, M.one, M.one);
        }
    }

    i64 log(u64 y) const {
        Val y_m = M.to(y);
        if (pair2_mode) return stages[0].find(M, M.mul(y_m, y_m), y_m);
        std::size_t m = stages.size();
        if (m == 1) return stages[0].find(M, y_m);

        Val Y[64];
        Y[m - 1] = y_m;
        for (std::size_t i = m - 1; i > 0; --i) Y[i - 1] = M.pow(Y[i], stages[i].order);
        u64 e = 0;
        Val g_neg_e = M.one;
        for (std::size_t i = 0; i < m; ++i) {
            Val target = Y[i];
            if (i > 0) target = M.mul(target, suffix_prod[i] == 1 ? g_neg_e : M.pow(g_neg_e, suffix_prod[i]));
            i64 k = stages[i].find(M, target);
            if (k < 0) return -1;
            e += (u64)k * prefix_prod[i];
            if (i + 1 < m) g_neg_e = M.mul(g_neg_e, stages[i].pow_inv(M, (u64)k));
        }
        return (i64)e;
    }
};

}

class DiscreteLogarithmTable {
    using u64 = std::uint64_t;
    using i64 = long long;
    using u128 = __uint128_t;
    using SolverMont32 = discrete_logarithm_table_detail::Solver<discrete_logarithm_table_detail::Mont32>;
    using SolverBarrett32 = discrete_logarithm_table_detail::Solver<discrete_logarithm_table_detail::Barrett32>;
    using Solver64 = discrete_logarithm_table_detail::Solver<discrete_logarithm_table_detail::Mul64>;

    i64 mod_ = 1, reduced_ = 1, divisor_ = 1, inv_start_div_ = 1, base_ = 0, offset_ = 0;
    std::vector<i64> pre_values_;
    std::vector<int> small_direct_;
    std::variant<std::monostate, SolverMont32, SolverBarrett32, Solver64> solver_;

    static i64 mul_mod(i64 a, i64 b, i64 m) { return (i64)((u128)(u64)a * (u64)b % (u64)m); }

public:
    DiscreteLogarithmTable(i64 x, i64 mod, i64 baby_steps = 0) : mod_(mod) {
        assert(mod >= 1 && baby_steps >= 0);
        if (mod == 1) return;
        x %= mod;
        if (x < 0) x += mod;

        i64 reduced = mod, start = 1, offset = 0, g = std::gcd(x, reduced);
        while (g > 1) {
            pre_values_.push_back(start);
            start = mul_mod(start, x, mod);
            ++offset;
            reduced /= g;
            g = std::gcd(reduced % g, g);
        }
        offset_ = offset;
        reduced_ = reduced;
        divisor_ = mod / reduced;
        if (reduced == 1) return;

        if (divisor_ > 1) {
            inv_start_div_ = discrete_logarithm_table_detail::inverse_ll(start / divisor_, reduced);
        }
        base_ = x % reduced;
        if (base_ == 1 || base_ == reduced - 1) return;

        if (reduced <= 4096) {
            small_direct_.assign((std::size_t)reduced, -1);
            i64 cur = 1;
            for (int e = 0; small_direct_[(std::size_t)cur] < 0; ++e) {
                small_direct_[(std::size_t)cur] = e;
                cur = cur * base_ % reduced;
            }
            return;
        }

        if ((u64)reduced < (1ULL << 31) && (reduced & 1)) {
            solver_.emplace<SolverMont32>().init((u64)reduced, (u64)base_, baby_steps);
        } else if ((u64)reduced <= UINT32_MAX) {
            solver_.emplace<SolverBarrett32>().init((u64)reduced, (u64)base_, baby_steps);
        } else {
            solver_.emplace<Solver64>().init((u64)reduced, (u64)base_, baby_steps);
        }
    }

    i64 log(i64 y) const {
        if (mod_ == 1) return 0;
        if ((u64)y >= (u64)mod_) {
            y %= mod_;
            if (y < 0) y += mod_;
        }
        if (offset_ > 0) {
            if (y % divisor_ != 0) {
                for (std::size_t i = 0; i < pre_values_.size(); ++i) {
                    if (pre_values_[i] == y) return (i64)i;
                }
                return -1;
            }
            if (reduced_ == 1) return offset_;
            y = (i64)((u128)(u64)(y / divisor_) * (u64)inv_start_div_ % (u64)reduced_);
        }
        if (y == 0) return -1;
        if (y == 1) return offset_;
        if (base_ == 1) return -1;
        if (base_ == reduced_ - 1) return y == reduced_ - 1 ? offset_ + 1 : -1;
        if (!small_direct_.empty()) {
            int ans = small_direct_[(std::size_t)y];
            return ans < 0 ? -1 : offset_ + ans;
        }
        i64 ans = -1;
        if (const auto *s = std::get_if<SolverMont32>(&solver_)) ans = s->log((u64)y);
        else if (const auto *s = std::get_if<SolverBarrett32>(&solver_)) ans = s->log((u64)y);
        else if (const auto *s = std::get_if<Solver64>(&solver_)) ans = s->log((u64)y);
        return ans < 0 ? -1 : offset_ + ans;
    }
};

#endif

/**
 * @brief modと底を固定した離散対数
 */
