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

    struct alignas(64) Block {
        U lo[16], weight[16];
    };
    struct Inner : Block {
        U cap[16];
        Inner() : Block{} { fill_n(cap, 16, ~U(0)); }
    };
    vector<Block> leaves;
    vector<Inner> levels[8];
    alignas(64) U base_cap[16];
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
    __attribute__((target("avx512f")))
    __m512i extend(int h, U k, const Update& p, U& low, U& limit, U& weight) {
        Block& b = h ? levels[h][k] : leaves[k];
        U *bounds = h ? levels[h][k].cap : base_cap;
        __m512i index = _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        int shift = h * 4;
        __m512i l = _mm512_slli_epi32(_mm512_add_epi32(index, _mm512_set1_epi32(k * 16)), shift);
        __m512i r = _mm512_add_epi32(l, _mm512_set1_epi32((1U << shift) - 1));
        __m512i begin = _mm512_set1_epi32(p.l), end = _mm512_set1_epi32(p.r);
        __mmask16 mask = _mm512_mask_cmplt_epu32_mask(_mm512_cmpge_epu32_mask(r, begin), l, end);
        __mmask16 full = _mm512_mask_cmplt_epu32_mask(_mm512_cmpge_epu32_mask(l, begin), r, end);
        __m512i a = _mm512_max_epu32(_mm512_load_si512(b.lo), _mm512_set1_epi32(low));
        __m512i v = _mm512_set1_epi32(p.value);
        mask &= _mm512_cmplt_epu32_mask(a, v);
        if (!mask) return _mm512_setzero_si512();
        bool pull = _mm512_mask_cmple_epu32_mask(mask, a, _mm512_set1_epi32(limit + (limit != ~U(0))));
        __m512i c = _mm512_load_si512(bounds);
        __m512i w = _mm512_load_si512(b.weight);
        __mmask16 direct = mask & full & _mm512_cmple_epu32_mask(v, c);
        U next = mask ^ direct;
        __m512i diff = _mm512_maskz_sub_epi32(direct, v, _mm512_max_epu32(a, _mm512_set1_epi32(p.floor)));
        __m512i even = _mm512_mul_epu32(diff, w);
        __m512i odd = _mm512_mul_epu32(_mm512_srli_epi64(diff, 32), _mm512_srli_epi64(w, 32));
        __m512i sum = _mm512_add_epi64(even, odd);
        a = _mm512_mask_mov_epi32(a, direct, v);
        _mm512_store_si512(b.lo, a);

        if (next) {
            check(h > 0);
            while (next) {
                int i = __builtin_ctz(next);
                next &= next - 1;
                sum = _mm512_add_epi64(sum, extend(h - 1, 16 * k + i, p, b.lo[i], bounds[i], b.weight[i]));
            }
            a = _mm512_load_si512(b.lo);
            c = _mm512_load_si512(bounds);
            w = _mm512_load_si512(b.weight);
        }
        if (!pull) return sum;
        low = _mm512_reduce_min_epu32(a);
        __mmask16 eq = _mm512_cmpeq_epu32_mask(a, _mm512_set1_epi32(low));
        limit = _mm512_reduce_min_epu32(_mm512_mask_sub_epi32(c, ~eq, a, _mm512_set1_epi32(1)));
        alignas(64) U terms[16];
        _mm512_store_si512(terms, _mm512_maskz_mov_epi32(eq, w));
        weight = 0;
        for (U term : terms) weight += term;
        return sum;
    }

    __attribute__((target("avx512f")))
    uint64_t simd(const Update& p) {
        alignas(64) uint64_t terms[8];
        _mm512_store_si512(terms, extend(top, 0, p, root, cap, root_weight));
        uint64_t sum = 0;
        for (auto term : terms) sum += term;
        return sum;
    }
#endif

    uint64_t scalar(int h, U k, const Update& p, U& low, U& limit, U& weight) {
        Block& b = h ? levels[h][k] : leaves[k];
        U *bounds = h ? levels[h][k].cap : base_cap;
        U shift = 4 * h;
        U base = (16 * k) << shift;
        U l = max(p.l, base) - base, r = p.r - base;
        U left = l >> shift, right = min((r - 1) >> shift, 15u);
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
                delta += scalar(h - 1, 16 * k + i, p, b.lo[i], bounds[i], b.weight[i]);
            }
        }
        if (!pull) return delta;
        U m = max(*min_element(b.lo, b.lo + 16), low);
        U c = ~U(0), w = 0;
        for (int i = 0; i < 16; ++i) {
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
        fill_n(base_cap, 16, ~U(0));
        if (!n) return;
        U len = n / 16 + (n % 16 != 0);
        leaves.resize(len);
        for (U i = 0; i < n; ++i) leaves[i >> 4].weight[i & 15] = weights[i];
        while (len > 1) {
            auto& v = levels[++top];
            v.resize(len / 16 + (len % 16 != 0));
            for (U i = 0; i < len; ++i) {
                const Block& b = top == 1 ? leaves[i] : levels[top - 1][i];
                for (U w : b.weight) v[i >> 4].weight[i & 15] += w;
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
        if (FIRIEXP_SIMD_HAS_AVX512F()) return simd(p);
#endif
        return scalar(top, 0, p, root, cap, root_weight);
    }
};

#endif

/**
 * @brief 区間 chmax と重み付き和の増分
 */
