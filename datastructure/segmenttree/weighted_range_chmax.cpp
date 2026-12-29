#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_WEIGHTED_RANGE_CHMAX_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_WEIGHTED_RANGE_CHMAX_CPP

#include "../../util/internal/simd.cpp"
#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>
#endif

class WeightedRangeChmax {
    using U = uint32_t;
    struct Update {
        U l, r, value, floor;
    };

    struct alignas(32) Block {
        U lo[8], weight[8];
    };
    struct Inner : Block {
        U cap[8];
        Inner() : Block{} { fill_n(cap, 8, ~U(0)); }
    };
    vector<Block> leaves;
    vector<Inner> levels[11];
    alignas(32) U base_cap[8];
    int top = 0;
    U n;
    U root = 0, cap = ~U(0), root_weight = 0;

    static void check([[maybe_unused]] bool ok) {
#if defined(assert)
        assert(ok);
#elif defined(LOCAL)
        if (!ok) std::abort();
#endif
    }

#if FIRIEXP_HAS_X86_SIMD && (defined(__GNUC__) || defined(__clang__))
    __attribute__((target("avx2")))
    static __m256i cmp_le_u32(__m256i a, __m256i b) {
        return _mm256_cmpeq_epi32(_mm256_min_epu32(a, b), a);
    }

    __attribute__((target("avx2")))
    static U hmin_epu32(__m256i x) {
        __m128i m = _mm_min_epu32(_mm256_castsi256_si128(x), _mm256_extracti128_si256(x, 1));
        m = _mm_min_epu32(m, _mm_shuffle_epi32(m, 0x4e));
        m = _mm_min_epu32(m, _mm_shuffle_epi32(m, 0xb1));
        return U(_mm_cvtsi128_si32(m));
    }

    template<bool Full>
    __attribute__((target("avx2")))
    __m256i extend(int h, U k, const Update& p, U& low, U& limit, U& weight) {
        Block& b = h ? levels[h][k] : leaves[k];
        U *bounds = h ? levels[h][k].cap : base_cap;
        __m256i a = _mm256_max_epu32(_mm256_load_si256((const __m256i*)b.lo), _mm256_set1_epi32(int(low)));
        __m256i v = _mm256_set1_epi32(int(p.value));
        __m256i ge = _mm256_cmpeq_epi32(_mm256_max_epu32(a, v), a);
        __m256i mask;
        __m256i full;
        if constexpr (Full) {
            mask = _mm256_andnot_si256(ge, _mm256_set1_epi32(-1));
            full = mask;
        } else {
            __m256i index = _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7);
            int shift = h * 3;
            __m256i l = _mm256_slli_epi32(_mm256_add_epi32(index, _mm256_set1_epi32(int(k * 8))), shift);
            __m256i r = _mm256_add_epi32(l, _mm256_set1_epi32(int((1U << shift) - 1)));
            __m256i begin = _mm256_set1_epi32(int(p.l)), end = _mm256_set1_epi32(int(p.r));
            mask = _mm256_andnot_si256(cmp_le_u32(end, l), cmp_le_u32(begin, r));
            if (h == 10) mask = _mm256_and_si256(mask, _mm256_setr_epi32(-1, -1, -1, -1, 0, 0, 0, 0));
            mask = _mm256_andnot_si256(ge, mask);
            full = _mm256_andnot_si256(cmp_le_u32(end, r), cmp_le_u32(begin, l));
        }
        if (_mm256_testz_si256(mask, mask)) return _mm256_setzero_si256();
        bool pull = !_mm256_testz_si256(
            mask, cmp_le_u32(a, _mm256_set1_epi32(int(limit + (limit != ~U(0))))));
        __m256i c = _mm256_load_si256((const __m256i*)bounds);
        __m256i w = _mm256_load_si256((const __m256i*)b.weight);
        __m256i direct = _mm256_and_si256(_mm256_and_si256(mask, full), cmp_le_u32(v, c));
        U next = U(_mm256_movemask_ps(_mm256_castsi256_ps(_mm256_xor_si256(mask, direct))));
        __m256i diff = _mm256_and_si256(
            direct, _mm256_sub_epi32(v, _mm256_max_epu32(a, _mm256_set1_epi32(int(p.floor)))));
        __m256i even = _mm256_mul_epu32(diff, w);
        __m256i odd = _mm256_mul_epu32(_mm256_srli_epi64(diff, 32), _mm256_srli_epi64(w, 32));
        __m256i sum = _mm256_add_epi64(even, odd);
        a = _mm256_blendv_epi8(a, v, direct);
        _mm256_store_si256((__m256i*)b.lo, a);

        if (next) {
            check(h > 0);
            U full_bits = Full ? 255u : U(_mm256_movemask_ps(_mm256_castsi256_ps(full)));
            while (next) {
                int i = __builtin_ctz(next);
                next &= next - 1;
                __m256i sub = (full_bits >> i & 1)
                    ? extend<true>(h - 1, 8 * k + i, p, b.lo[i], bounds[i], b.weight[i])
                    : extend<false>(h - 1, 8 * k + i, p, b.lo[i], bounds[i], b.weight[i]);
                sum = _mm256_add_epi64(sum, sub);
            }
            a = _mm256_load_si256((const __m256i*)b.lo);
            c = _mm256_load_si256((const __m256i*)bounds);
            w = _mm256_load_si256((const __m256i*)b.weight);
        }
        if (!pull) return sum;
        low = hmin_epu32(a);
        __m256i eq = _mm256_cmpeq_epi32(a, _mm256_set1_epi32(int(low)));
        limit = hmin_epu32(_mm256_blendv_epi8(_mm256_sub_epi32(a, _mm256_set1_epi32(1)), c, eq));
        __m256i ww = _mm256_and_si256(eq, w);
        __m128i s = _mm_add_epi32(_mm256_castsi256_si128(ww), _mm256_extracti128_si256(ww, 1));
        s = _mm_add_epi32(s, _mm_shuffle_epi32(s, 0x4e));
        s = _mm_add_epi32(s, _mm_shuffle_epi32(s, 0xb1));
        weight = U(_mm_cvtsi128_si32(s));
        return sum;
    }

    __attribute__((target("avx2")))
    uint64_t simd(const Update& p) {
        alignas(32) uint64_t terms[4];
        _mm256_store_si256((__m256i*)terms, extend<false>(top, 0, p, root, cap, root_weight));
        return terms[0] + terms[1] + terms[2] + terms[3];
    }
#endif

    uint64_t scalar(int h, U k, const Update& p, U& low, U& limit, U& weight) {
        Block& b = h ? levels[h][k] : leaves[k];
        U *bounds = h ? levels[h][k].cap : base_cap;
        U shift = 3 * h;
        U base = (8 * k) << shift;
        U l = max(p.l, base) - base, r = p.r - base;
        U left = l >> shift, right = min((r - 1) >> shift, h == 10 ? 3u : 7u);
        U from = left + ((l & ((1u << shift) - 1)) != 0);
        U span = max(r >> shift, from) - from;
        uint64_t delta = 0;
        U second = limit + (limit != ~U(0));
        U floor = max(low, p.floor);
        bool pull = false;
        for (U i = left; i <= right; ++i) {
            U a = b.lo[i];
            if (p.value <= a) continue;
            pull |= a <= second;
            if (i - from < span && p.value <= bounds[i]) {
                delta += uint64_t(p.value - max(a, floor)) * b.weight[i];
                b.lo[i] = p.value;
            } else {
                check(h > 0);
                b.lo[i] = max(a, low);
                delta += scalar(h - 1, 8 * k + i, p, b.lo[i], bounds[i], b.weight[i]);
            }
        }
        if (!pull) return delta;
        U m = max(*min_element(b.lo, b.lo + 8), low);
        U c = ~U(0), w = 0;
        for (int i = 0; i < 8; ++i) {
            U mask = 0u - (b.lo[i] <= m);
            c = min(c, (mask & bounds[i]) | (~mask & (b.lo[i] - 1)));
            w += mask & b.weight[i];
        }
        low = m;
        limit = c;
        weight = w;
        return delta;
    }

public:
    explicit WeightedRangeChmax(const vector<U>& weights) : n(weights.size()) {
        check(weights.size() == n);
#if defined(LOCAL)
        uint64_t sum = 0;
        for (U w : weights) sum += w;
        check(sum <= ~U(0));
#endif
        fill_n(base_cap, 8, ~U(0));
        if (!n) return;
        U len = n / 8 + (n % 8 != 0);
        leaves.resize(len);
        for (U i = 0; i < n; ++i) leaves[i >> 3].weight[i & 7] = weights[i];
        while (len > 1) {
            auto& v = levels[++top];
            v.resize(len / 8 + (len % 8 != 0));
            for (U i = 0; i < len; ++i) {
                const Block& b = top == 1 ? leaves[i] : levels[top - 1][i];
                for (U w : b.weight) v[i >> 3].weight[i & 7] += w;
            }
            len = v.size();
        }
        const Block& root_block = top ? levels[top][0] : leaves[0];
        for (U w : root_block.weight) root_weight += w;
    }

    uint64_t chmax(U l, U r, U value, U floor = 0) {
        check(l <= n && r <= n);
        if (l >= r || value <= root) return 0;
        if (l == 0 && r == n && value <= cap) {
            uint64_t delta = value - max(root, min(floor, value));
            root = value;
            return delta * root_weight;
        }
        Update p{l, r, value, min(floor, value)};
#if FIRIEXP_HAS_X86_SIMD
        if (FIRIEXP_SIMD_HAS_AVX2()) return simd(p);
#endif
        return scalar(top, 0, p, root, cap, root_weight);
    }
};

#endif

/**
 * @brief 区間 chmax と重み付き和の増分
 */
