#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_DISCRETE_LOGARITHM_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_DISCRETE_LOGARITHM_CPP

#include "../prime/primefactor_ll.cpp"

inline long long discrete_logarithm_mul(long long a, long long b, long long mod) {
    return (long long)((__int128_t)a * b % mod);
}

namespace discrete_logarithm_detail {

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

inline u64 hash_u32(u32 x) {
    return (u64)x * 0x9e3779b97f4a7c15ULL;
}

inline u64 hash_u64(u64 x) {
    x ^= x >> 30;
    x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27;
    x *= 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

inline i64 inverse_ll(i64 a, i64 mod) {
    i64 b = mod;
    i128 u = 1, v = 0;
    while (b) {
        i64 q = a / b;
        i64 next = a % b;
        a = b;
        b = next;
        i128 coeff = u - (i128)q * v;
        u = v;
        v = coeff;
    }
    if (u < 0) u += mod;
    return (i64)u;
}

struct Mont32 {
    using Val = u32;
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

    inline u32 mul(u32 a, u32 b) const {
        return reduce((u64)a * b);
    }

    inline u32 to(u64 a) const {
        return mul((u32)a, r2);
    }

    inline u32 pow(u32 a, u64 e) const {
        if (e == 0) return one;
        while ((e & 1) == 0) {
            a = mul(a, a);
            e >>= 1;
        }
        u32 r = a;
        while (e >>= 1) {
            a = mul(a, a);
            if (e & 1) r = mul(r, a);
        }
        return r;
    }
};

struct Barrett32 {
    using Val = u32;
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

    inline u32 to(u64 a) const {
        return (u32)a;
    }

    inline u32 pow(u32 a, u64 e) const {
        if (e == 0) return one;
        while ((e & 1) == 0) {
            a = mul(a, a);
            e >>= 1;
        }
        u32 r = a;
        while (e >>= 1) {
            a = mul(a, a);
            if (e & 1) r = mul(r, a);
        }
        return r;
    }
};

struct Mul64 {
    using Val = u64;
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
        if (use_mont) return reduce((u128)a * b);
        return (u64)((u128)a * b % mod);
    }

    inline u64 to(u64 a) const {
        return use_mont ? reduce((u128)a * r2) : a;
    }

    inline u64 pow(u64 a, u64 e) const {
        if (e == 0) return one;
        while ((e & 1) == 0) {
            a = mul(a, a);
            e >>= 1;
        }
        u64 r = a;
        while (e >>= 1) {
            a = mul(a, a);
            if (e & 1) r = mul(r, a);
        }
        return r;
    }
};

template<class Val>
struct ReusableTable {
    struct Slot {
        Val key;
        u32 exp;
        u32 gen;
    };
    std::vector<Slot> slots;
    u32 gen = 0;
    u32 mask = 0;
    int shift = 0;

    static inline u64 hash_val(Val v) {
        if constexpr (sizeof(Val) == 4) return hash_u32(v);
        else return hash_u64(v);
    }

    void reset(u64 count) {
        int bits = 4;
        while ((1ULL << bits) < count * 2) ++bits;
        u32 cap = 1U << bits;
        if (slots.size() < cap) {
            slots.assign(cap, Slot{0, 0, 0});
            gen = 1;
        } else if (++gen == 0) {
            for (auto &s : slots) s.gen = 0;
            gen = 1;
        }
        mask = cap - 1;
        shift = 64 - bits;
    }

    inline void insert(Val key, u32 exp) {
        u32 s = (u32)(hash_val(key) >> shift);
        while (slots[s].gen == gen) s = (s + 1) & mask;
        slots[s] = Slot{key, exp, gen};
    }

    inline i64 find(Val key) const {
        u32 s = (u32)(hash_val(key) >> shift);
        while (slots[s].gen == gen) {
            if (slots[s].key == key) return (i64)slots[s].exp;
            s = (s + 1) & mask;
        }
        return -1;
    }
};

template<class Val>
ReusableTable<Val> &scratch_table() {
    thread_local ReusableTable<Val> table;
    return table;
}

template<class Mul>
struct PrimeOrderBSGS {
    using Val = typename Mul::Val;
    const Mul &M;
    u64 order;
    u64 width = 0;
    u64 num_giants = 0;
    Val base_m;
    Val inv_step_1 = 0;
    Val step_inv[8]{};
    Val step_inv_8 = 0;
    bool built = false;

    PrimeOrderBSGS(const Mul &mul, u64 q, Val b_m) : M(mul), order(q), base_m(b_m) {}

    void ensure_built() {
        if (built) return;
        built = true;
        width = (u64)std::sqrt((long double)order) + 1;
        if (width > order) width = order;
        num_giants = (order + width - 1) / width;

        auto &tab = scratch_table<Val>();
        tab.reset(width);

        if (width <= 256) {
            Val cur = M.one;
            for (u32 e = 0; e < (u32)width; ++e) {
                tab.insert(cur, e);
                cur = M.mul(cur, base_m);
            }
        } else {
            constexpr int kChains = 4;
            u32 chunk = (u32)((width + kChains - 1) / kChains);
            Val cur[kChains];
            cur[0] = M.one;
            Val step_chunk = M.pow(base_m, chunk);
            for (int c = 1; c < kChains; ++c) cur[c] = M.mul(cur[c - 1], step_chunk);

            constexpr int kBuf = 32;
            Val b_key[kBuf];
            u32 b_exp[kBuf], b_slot[kBuf];
            int bi = 0;
            u32 mask = tab.mask;
            int shift = tab.shift;
            u32 gen = tab.gen;
            auto *slots = tab.slots.data();

            auto flush = [&](int cnt) {
                for (int i = 0; i < cnt; ++i) {
                    u32 s = b_slot[i];
                    while (slots[s].gen == gen) s = (s + 1) & mask;
                    slots[s] = {b_key[i], b_exp[i], gen};
                }
            };

            for (u32 step = 0; step < chunk; ++step) {
                for (int c = 0; c < kChains; ++c) {
                    u32 e = (u32)c * chunk + step;
                    if (e >= (u32)width) continue;
                    Val v = cur[c];
                    cur[c] = M.mul(v, base_m);
                    u32 s = (u32)(ReusableTable<Val>::hash_val(v) >> shift);
                    prefetch_read(&slots[s]);
                    b_key[bi] = v;
                    b_exp[bi] = e;
                    b_slot[bi] = s;
                    if (++bi == kBuf) {
                        flush(kBuf);
                        bi = 0;
                    }
                }
            }
            if (bi) flush(bi);
        }

        inv_step_1 = M.pow(base_m, order - width);
        step_inv[0] = M.one;
        for (int i = 1; i < 8; ++i) step_inv[i] = M.mul(step_inv[i - 1], inv_step_1);
        step_inv_8 = M.mul(step_inv[7], inv_step_1);
    }

    i64 solve(Val target) {
        if (target == M.one) return 0;
        if (order == 2) return target == base_m ? 1 : -1;
        if (order <= 32) {
            Val cur = base_m;
            for (u64 e = 1; e < order; ++e) {
                if (cur == target) return (i64)e;
                cur = M.mul(cur, base_m);
            }
            return -1;
        }
        ensure_built();
        const auto &tab = scratch_table<Val>();
        if (num_giants < 8) {
            Val cur = target;
            for (u64 gi = 0; gi < num_giants; ++gi) {
                i64 e = tab.find(cur);
                if (e >= 0) {
                    u64 ans = gi * width + (u64)e;
                    if (ans < order) return (i64)ans;
                }
                cur = M.mul(cur, inv_step_1);
            }
            return -1;
        }

        const auto *slots = tab.slots.data();
        const u32 mask = tab.mask;
        const int shift = tab.shift;
        const u32 gen = tab.gen;

        Val cur[8], ncur[8];
        u32 idx[8], nidx[8];
        for (int j = 0; j < 8; ++j) {
            Val v = M.mul(target, step_inv[j]);
            u32 s = (u32)(ReusableTable<Val>::hash_val(v) >> shift);
            prefetch_read(&slots[s]);
            cur[j] = v;
            idx[j] = s;
        }
        for (u64 base = 0; base < num_giants; base += 8) {
            u64 lim = std::min<u64>(8, num_giants - base);
            bool has_next = (base + 8 < num_giants);
            if (has_next) {
                u64 nlim = std::min<u64>(8, num_giants - (base + 8));
                for (u64 j = 0; j < nlim; ++j) {
                    Val v = M.mul(cur[j], step_inv_8);
                    u32 s = (u32)(ReusableTable<Val>::hash_val(v) >> shift);
                    prefetch_read(&slots[s]);
                    ncur[j] = v;
                    nidx[j] = s;
                }
            }
            for (u64 j = 0; j < lim; ++j) {
                u32 s = idx[j];
                Val v = cur[j];
                while (slots[s].gen == gen) {
                    if (slots[s].key == v) {
                        u64 ans = (base + j) * width + slots[s].exp;
                        if (ans < order) return (i64)ans;
                        break;
                    }
                    s = (s + 1) & mask;
                }
            }
            if (has_next) {
                u64 nlim = std::min<u64>(8, num_giants - (base + 8));
                for (u64 j = 0; j < nlim; ++j) {
                    cur[j] = ncur[j];
                    idx[j] = nidx[j];
                }
            }
        }
        return -1;
    }
};

template<class Mul>
i64 solve_coprime(u64 x, u64 y, u64 mod, u64 k, i64 add) {
    using Val = typename Mul::Val;
    Mul M;
    M.init(mod);
    Val x_m = M.to(x);
    Val y_m = M.to(y);
    Val k_m = M.to(k);

    Val cur = k_m;
    u64 quick = mod <= 256 ? mod : 32;
    for (u64 e = 1; e <= quick; ++e) {
        cur = M.mul(cur, x_m);
        if (cur == y_m) return add + (i64)e;
        if (cur == k_m) return -1;
    }

    Val y0_m = k == 1 ? y_m : M.mul(y_m, M.to((u64)inverse_ll((i64)k, (i64)mod)));

    auto r_pf = prime_factor((i64)mod);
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
    std::vector<std::pair<u64, int>> ord_pp;
    for (const auto &kv : merged) {
        u64 q = kv.first;
        u64 q_pow = 1;
        for (int c = 0; c < kv.second; ++c) q_pow *= q;
        u64 tmp = N / q_pow;
        Val v = M.pow(x_m, tmp);
        int actual = 0;
        while (v != M.one) {
            v = M.pow(v, q);
            tmp *= q;
            ++actual;
        }
        N = tmp;
        if (actual > 0) ord_pp.push_back({q, actual});
    }

    if (M.pow(y0_m, N) != M.one) return -1;

    Val x_inv_m = M.pow(x_m, N - 1);
    u64 e_acc = 0, mod_acc = 1;

    for (const auto &kv : ord_pp) {
        u64 q = kv.first;
        int c = kv.second;
        Val base_q = M.pow(x_m, N / q);
        PrimeOrderBSGS<Mul> bsgs(M, q, base_q);

        u64 e_q = 0, q_pow = 1, exp_shift = N / q;
        Val cur_y = y0_m;
        Val step_inv = x_inv_m;

        for (int t = 0; t < c; ++t) {
            Val z = M.pow(cur_y, exp_shift);
            i64 d = bsgs.solve(z);
            if (d < 0) return -1;
            e_q += (u64)d * q_pow;
            if (t + 1 < c) {
                if (d > 0) cur_y = M.mul(cur_y, M.pow(step_inv, (u64)d));
                step_inv = M.pow(step_inv, q);
                q_pow *= q;
                exp_shift /= q;
            }
        }
        u64 m2 = q_pow * q;
        if (mod_acc == 1) {
            e_acc = e_q;
            mod_acc = m2;
        } else {
            u64 inv = (u64)inverse_ll((i64)(mod_acc % m2), (i64)m2);
            u64 diff = (e_q + m2 - e_acc % m2) % m2;
            u64 factor = (u64)((u128)diff * inv % m2);
            e_acc += factor * mod_acc;
            mod_acc *= m2;
        }
    }

    if (M.pow(x_m, e_acc) != y0_m) return -1;
    return add + (i64)e_acc;
}

}

inline long long discrete_logarithm(long long x, long long y, long long mod) {
    assert(mod >= 1);
    if (mod == 1) return 0;
    x %= mod;
    y %= mod;
    if (x < 0) x += mod;
    if (y < 0) y += mod;
    if (y == 1) return 0;

    long long add = 0, k = 1;
    while (true) {
        long long g = std::gcd(x, mod);
        if (g == 1) break;
        if (y == k) return add;
        if (y % g != 0) return -1;
        y /= g;
        mod /= g;
        ++add;
        k = discrete_logarithm_mul(k, x / g, mod);
    }
    if (k == y) return add;
    if (std::gcd(y, mod) != 1) return -1;
    x %= mod;
    if ((std::uint64_t)mod < (1ULL << 31) && (mod & 1)) {
        return discrete_logarithm_detail::solve_coprime<discrete_logarithm_detail::Mont32>(
            (std::uint64_t)x, (std::uint64_t)y, (std::uint64_t)mod, (std::uint64_t)k, add);
    }
    if ((std::uint64_t)mod <= UINT32_MAX) {
        return discrete_logarithm_detail::solve_coprime<discrete_logarithm_detail::Barrett32>(
            (std::uint64_t)x, (std::uint64_t)y, (std::uint64_t)mod, (std::uint64_t)k, add);
    }
    return discrete_logarithm_detail::solve_coprime<discrete_logarithm_detail::Mul64>(
        (std::uint64_t)x, (std::uint64_t)y, (std::uint64_t)mod, (std::uint64_t)k, add);
}

#endif

/**
 * @brief 離散対数(Discrete Logarithm)
 */
