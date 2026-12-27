#ifndef FIRIEXP_LIBRARY_MATH_INTEGER_BIGINTEGER_CPP
#define FIRIEXP_LIBRARY_MATH_INTEGER_BIGINTEGER_CPP

#include "../internal/ntt_radix4.cpp"

namespace BigIntegerDetail {
using u32 = unsigned int;
using u64 = unsigned long long;

template<u32 M>
struct Residue {
    u32 val;
    Residue(u64 x = 0) : val(x % M) {}
    static Residue raw(u32 x) { Residue r; r.val = x; return r; }
    Residue operator+(Residue b) const { return val + b.val; }
    Residue operator-(Residue b) const { return val + M - b.val; }
    Residue operator*(Residue b) const { return u64(val) * b.val; }
    Residue &operator*=(Residue b) { return *this = *this * b; }
};

inline constexpr u32 P = 998244353, Q = 1004535809;
template<u32 M> using Plan = NttPlan<M, 3, Residue<M>>;
struct Spectrum {
    vector<Residue<P>> x;
    vector<Residue<Q>> y;
};

#ifdef __SIZEOF_INT128__
using u128 = unsigned __int128;
template<class T> inline constexpr bool wide = is_same_v<T, __int128> || is_same_v<T, u128>;
#else
using u128 = u64;
template<class T> inline constexpr bool wide = false;
#endif

template<class T>
using EnableIntegral = enable_if_t<(is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8)
                                   || is_same_v<T, bool> || wide<T>, int>;

struct DecimalRadix {
    static constexpr u64 BASE = 100000000;
    static constexpr u32 META_BASE = 10000;
    static constexpr int IO_BASE = 10;
};

struct HexRadix {
    static constexpr u64 BASE = 1ULL << 32;
    static constexpr u32 META_BASE = 1u << 16;
    static constexpr int IO_BASE = 16;
};

template<class Radix>
struct Magnitude {
    using Digits = vector<u32>;
    using Ref = const Digits &;
    using DivResult = pair<Digits, Digits>;
    static constexpr u64 BASE = Radix::BASE;
    static constexpr u32 META_BASE = Radix::META_BASE;
    static constexpr bool decimal = Radix::IO_BASE == 10;
    static constexpr size_t CYCLIC_MIN = 4096;

    static size_t ceil_pow2(size_t n) {
        size_t k = 1;
        while (k < n) k *= 2;
        return k;
    }

    static void trim(Digits &a) {
        while (!a.empty() && a.back() == 0) a.pop_back();
    }

    static int compare(Ref a, Ref b) {
        if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
        for (size_t i = a.size(); i-- > 0;) {
            if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
        }
        return 0;
    }

    static void increment(Digits &a, size_t i = 0) {
        while (i < a.size() && u64(a[i]) + 1 == BASE) a[i++] = 0;
        if (i == a.size()) a.push_back(1);
        else ++a[i];
    }

    static bool add_to(u32 *a, Ref b) {
        u64 carry = 0;
        for (size_t i = 0; i < b.size(); ++i) {
            u64 value = u64(a[i]) + b[i] + carry;
            carry = value >= BASE;
            a[i] = u32(value - carry * BASE);
        }
        return carry;
    }

    static void add(Digits &a, Ref b) {
        if (a.size() < b.size()) a.resize(b.size());
        if (add_to(a.data(), b)) increment(a, b.size());
    }

    static void decrement(Digits &a, size_t i = 0) {
        while (i < a.size() && a[i] == 0) a[i++] = u32(BASE - 1);
        assert(i < a.size());
        --a[i];
        trim(a);
    }

    static void subtract(Digits &a, Ref b) {
        u64 borrow = 0;
        size_t i = 0;
        for (; i < b.size(); ++i) {
            u64 value = u64(b[i]) + borrow;
            borrow = a[i] < value;
            a[i] = u32(u64(a[i]) + borrow * BASE - value);
        }
        if (borrow) decrement(a, i);
        else trim(a);
    }

    template<class U>
    static void append_carry(Digits &a, U carry) {
        for (; carry; carry /= BASE) a.push_back(u32(carry % BASE));
    }

    static void multiply_small(Digits &a, u32 b, u64 carry = 0) {
        if (b == 0) a.clear();
        if (b == 1 && !carry) return;
        for (u32 &digit : a) {
            u64 value = u64(digit) * b + carry;
            digit = u32(value % BASE);
            carry = value / BASE;
        }
        append_carry(a, carry);
    }

    static u32 divide_small(Digits &a, u32 b) {
        assert(b);
        u64 remainder = 0;
        for (size_t i = a.size(); i-- > 0;) {
            u64 value = remainder * BASE + a[i];
            a[i] = u32(value / b);
            remainder = value % b;
        }
        trim(a);
        return u32(remainder);
    }

    static Digits high(Ref a, size_t drop) {
        if (drop >= a.size()) return {};
        return Digits(a.begin() + drop, a.end());
    }

#if defined(__SIZEOF_INT128__) && defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    using Acc = u128;
    using Word = u64;
#else
    using Acc = u64;
    using Word = u32;
#endif
    static constexpr size_t step = sizeof(Word) / sizeof(u32);

    static Word pack(const u32 *p) {
        Word x;
        __builtin_memcpy(&x, p, sizeof x);
        return x;
    }

    template<bool Sub>
    static Word muladd(u32 *a, Ref b, Word q) {
        constexpr Word mask = Sub ? ~Word(0) : 0;
        Word carry = 0;
        size_t i = 0, n = b.size();
        for (; i + step <= n; i += step) {
            Acc t = Acc(q) * pack(b.data() + i) + (pack(a + i) ^ mask) + carry;
            Word x = Word(t) ^ mask;
            __builtin_memcpy(a + i, &x, sizeof x);
            carry = t >> (32 * step);
        }
        if (i < n) {
            Acc t = Acc(q) * b[i] + (a[i] ^ u32(mask)) + carry;
            a[i] = u32(t) ^ u32(mask);
            carry = t >> 32;
        }
        return carry;
    }

    static Digits schoolbook(Ref a, Ref b) {
        Digits z(a.size() + b.size());
        if constexpr (!decimal) {
            size_t i = 0;
            for (; i + step <= a.size(); i += step) {
                Word hi = muladd<false>(z.data() + i, b, pack(a.data() + i));
                z[i + b.size()] = u32(hi);
                if constexpr (step == 2) z[i + b.size() + 1] = u64(hi) >> 32;
            }
            if (i < a.size()) z[i + b.size()] = muladd<false>(z.data() + i, b, a[i]);
        } else {
            u64 carry = 0;
            for (size_t k = 0; k + 1 < z.size(); ++k) {
                size_t begin = k < b.size() ? 0 : k - b.size() + 1, end = min(a.size(), k + 1);
                u64 x = 0;
                for (size_t i = begin; i < end; ++i) x += u64(a[i]) * b[k - i];
                x += carry;
                z[k] = u32(x % BASE);
                carry = x / BASE;
            }
            z.back() = u32(carry);
        }
        trim(z);
        return z;
    }

    template<u32 M>
    static void product(Ref a, Ref b, size_t n, bool square,
                        vector<Residue<M>> &x, vector<Residue<M>> &y) {
        Plan<M> plan;
        auto scale = plan.inv_size(n);
        auto forward = [&](Ref v, auto &z, bool scaled) {
            z.resize(n);
            for (size_t i = 0; i < v.size(); ++i) {
                z[2 * i].val = v[i] % META_BASE;
                z[2 * i + 1].val = v[i] / META_BASE;
            }
            if (scaled) for (size_t i = 0; i < 2 * v.size(); ++i) z[i] *= scale;
            fill(z.begin() + 2 * v.size(), z.end(), 0);
            plan.transform(z, false);
        };
        forward(a, x, false);
        if (square) {
            for (auto &t : x) t = t * t * scale;
        } else {
            if (y.size() != n) forward(b, y, true);
            for (size_t i = 0; i < n; ++i) x[i] *= y[i];
        }
        plan.transform(x, true);
    }

    static Digits transform(Ref a, Ref b, size_t cycle, Spectrum &x,
                            Spectrum &y, bool square, bool reuse = false) {
        size_t terms = cycle ? 2 * cycle : 2 * (a.size() + b.size()) - 1
                       - (a.back() < META_BASE) - (b.back() < META_BASE);
        size_t n = ceil_pow2(terms);
        assert(n <= (1u << min(Plan<P>::max_base, Plan<Q>::max_base)));
        assert(n >= 2 * max(a.size(), b.size()));
        product(a, b, n, square, x.x, y.x);
        if (!reuse) y = {};
        product(a, b, n, square, x.y, y.y);
        if (!reuse) y = {};
        constexpr u64 inv = Plan<Q>::table.power(P, Q - 2);
        auto coef = [&](size_t i) {
            u64 u = x.x[i].val;
            return u + P * ((x.y[i].val + Q - u) * inv % Q);
        };
        Digits z((terms + 1) / 2);
        u64 c = 0;
        for (size_t i = 0; i < z.size(); ++i) {
            c += coef(2 * i);
            u32 low = c % META_BASE;
            c = c / META_BASE + coef(2 * i + 1);
            z[i] = low + u32(c % META_BASE) * META_BASE;
            c /= META_BASE;
        }
        append_carry(z, c);
        trim(z);
        if (cycle) cyclic_normalize(z, cycle);
        return z;
    }

    static void karatsuba(const u64 *a, const u64 *b, u64 *c, u64 *t, size_t n) {
        if (n <= 32) {
            fill_n(c, 2 * n, u64(0));
            for (size_t i = 0; i < n; ++i)
                for (size_t j = 0; j < n; ++j) c[i + j] += u64(u32(a[i])) * u32(b[j]);
            return;
        }
        size_t k = n / 2;
        karatsuba(a, b, c, t, k);
        karatsuba(a + k, b + k, c + n, t, k);
        for (size_t i = 0; i < k; ++i) {
            t[i] = a[i] + a[i + k];
            t[i + k] = b[i] + b[i + k];
        }
        karatsuba(t, t + k, t + n, t + 2 * n, k);
        for (size_t i = 0; i < n; ++i) t[n + i] -= c[i] + c[n + i];
        for (size_t i = 0; i < n; ++i) c[k + i] += t[n + i];
    }

    static Digits medium(Ref a, Ref b) {
        size_t n = max(a.size(), b.size()), k = ceil_pow2((n + 31) / 32);
        assert(k * BASE <= (1ULL << 32));
        n = (n + k - 1) / k * k;
        vector<u64> work(8 * n);
        auto *x = work.data(), *y = x + n, *z = y + n;
        copy(a.begin(), a.end(), x);
        copy(b.begin(), b.end(), y);
        karatsuba(x, y, z, z + 2 * n, n);
        Digits r(a.size() + b.size());
        u64 carry = 0;
        for (size_t i = 0; i < r.size(); ++i) {
            carry += z[i];
            r[i] = u32(carry % BASE);
            carry /= BASE;
        }
        trim(r);
        return r;
    }

    static size_t cutoff(size_t avx, size_t scalar) {
        return FIRIEXP_SIMD_HAS_AVX2() ? (decimal ? avx : 128 * step) : (decimal ? scalar : 448 * step);
    }

    static Digits multiply(Ref a, Ref b) {
        if (a.empty() || b.empty()) return {};
        size_t small = min(a.size(), b.size()), large = max(a.size(), b.size());
        if (small == 1) {
            Digits result = a.size() == 1 ? b : a;
            multiply_small(result, a.size() == 1 ? a[0] : b[0]);
            return result;
        }
        if (decimal && small >= 80 && large <= 384 && 3 * large <= 4 * small) return medium(a, b);
        if (small <= cutoff(128, 640) || u64(small) * large <= (decimal ? 65536 : 40000))
            return a.size() < b.size() ? schoolbook(a, b) : schoolbook(b, a);
        Spectrum x, y;
        if (a.size() < b.size()) return transform(b, a, 0, x, y, false);
        return transform(a, b, 0, x, y, &a == &b || a == b);
    }

    static DivResult knuth(Digits a, Ref b) {
        assert(b.size() >= 2 && b.back() >= BASE / 2);
        if (compare(a, b) < 0) return {{}, std::move(a)};
        size_t n = b.size(), count = a.size() - n + 1;
        Digits quot(count);
        a.push_back(0);
        for (size_t j = count; j-- > 0;) {
            u64 numerator = u64(a[j + n]) * BASE + a[j + n - 1];
            u64 q = numerator / b.back(), r = numerator % b.back();
            if (q >= BASE) { q = BASE - 1; r = numerator - q * b.back(); }
            while (r < BASE && q * b[n - 2] > r * BASE + a[j + n - 2]) {
                --q;
                r += b.back();
            }
            if (!q) continue;
            u64 carry = 0;
            if constexpr (!decimal) carry = muladd<true>(a.data() + j, b, q);
            else for (size_t i = 0; i < n; ++i) {
                u64 p = q * b[i] + (BASE - 1 - a[j + i]);
                u32 d = u32(BASE - 1 - p % BASE) - u32(carry);
                a[j + i] = d + (d >> 31) * u32(BASE);
                carry = p / BASE + (d >> 31);
            }
            if (a[j + n] < carry) {
                --q;
                add_to(a.data() + j, b);
            }
            quot[j] = u32(q);
        }
        a.resize(n);
        trim(a); trim(quot);
        return {std::move(quot), std::move(a)};
    }

    static void cyclic_normalize(Digits &a, size_t size) {
        while (a.size() > size) {
            Digits extra = high(a, size);
            a.resize(size);
            add(a, extra);
        }
        if (a.size() == size && all_of(a.begin(), a.end(), [](u32 x) { return x == BASE - 1; })) a.clear();
        trim(a);
    }

    struct FixedMultiplier {
        const Digits &factor;
        Spectrum fixed{};

        Digits product(Ref a, Spectrum &work, size_t cycle = 0) {
            if (!cycle && min(a.size(), factor.size()) <= cutoff(192, 448)) return multiply(a, factor);
            return transform(a, factor, cycle, work, fixed, false, true);
        }
    };

    static Digits cyclic_difference(Digits a, Ref b, size_t size) {
        cyclic_normalize(a, size);
        if (compare(a, b) >= 0) subtract(a, b);
        else {
            Digits modulus(size, u32(BASE - 1));
            subtract(modulus, b);
            add(a, modulus);
        }
        return a;
    }

    static Digits reciprocal(Ref b) {
        assert(b.size() >= 2 && b.back() >= BASE / 2);
        size_t n = b.size();
        if (n <= 64) {
            Digits power(2 * n + 1);
            power.back() = 1;
            return knuth(std::move(power), b).first;
        }
        size_t h = (n + 1) / 2 + 1;
        Digits x = reciprocal(high(b, n - h));
        for (int i = 0; i < 4; ++i) decrement(x);
        size_t size = ceil_pow2(n + 1);
        FixedMultiplier fixed{x};
        Spectrum work;
        Digits error;
        if (size >= CYCLIC_MIN && size < n + x.size() - 1) {
            error.resize((n + h) % size + 1);
            error.back() = 1;
            error = cyclic_difference(std::move(error), fixed.product(b, work, size), size);
        } else {
            error.resize(n + h + 1);
            error.back() = 1;
            subtract(error, fixed.product(b, work));
        }
        Digits correction = high(fixed.product(error, work), 2 * h);
        x.insert(x.begin(), n - h, 0);
        add(x, correction);
        return x;
    }

    struct BlockProducts {
        FixedMultiplier inverse, divisor;
        Spectrum work{};
    };

    static DivResult divide_with_inverse(Ref a, Ref b, size_t k, BlockProducts &w) {
        Digits top = high(a, b.size() - k);
        Digits q = high(w.inverse.product(top, w.work), 2 * k);
        size_t size = ceil_pow2(b.size() + 1);
        Digits r;
        if (size >= CYCLIC_MIN && q.size() > 32 && size < q.size() + b.size() - 1) {
            r = cyclic_difference(a, w.divisor.product(q, w.work, size), size);
            if (r.size() > b.size() + 1 ||
                (r.size() == b.size() + 1 && r.back() >= 3)) {
                decrement(q);
                add(r, b);
                cyclic_normalize(r, size);
            }
        } else {
            Digits product = w.divisor.product(q, w.work);
            if (compare(product, a) > 0) {
                decrement(q);
                subtract(product, b);
            }
            r = a;
            subtract(r, product);
        }
        for (int i = 0; i < 2 && compare(r, b) >= 0; ++i) {
            increment(q);
            subtract(r, b);
        }
        assert(compare(r, b) < 0);
        return {std::move(q), std::move(r)};
    }

    static DivResult newton(Ref a, Ref b) {
        size_t m = b.size(), end = a.size() - m;
        size_t k = min(end + 1, (m + 1) / 2 + 1);
        if (end >= 4 * k && k > 192) {
            size_t shorter = ceil_pow2(3 * k) / 6;
            if (shorter * 8 >= k * 7) k = shorter;
        }
        Digits inverse = reciprocal(high(b, m - k));
        BlockProducts w{{inverse}, {b}};
        if (end + 1 <= k) return divide_with_inverse(a, b, k, w);
        size_t step = k - 1;
        Digits q(end + 1), r = high(a, end);
        if (compare(r, b) >= 0) {
            q[end] = 1;
            subtract(r, b);
        }
        while (end) {
            size_t begin = end > step ? end - step : 0;
            Digits block(a.begin() + begin, a.begin() + end);
            block.insert(block.end(), r.begin(), r.end());
            trim(block);
            auto qr = divide_with_inverse(block, b, k, w);
            copy(qr.first.begin(), qr.first.end(), q.begin() + begin);
            r = std::move(qr.second);
            end = begin;
        }
        trim(q);
        return {std::move(q), std::move(r)};
    }

    static DivResult divide(Ref a, Ref b) {
        assert(!b.empty());
        if (b.size() == 1) {
            if (a.size() == 1) {
                u32 q = a[0] / b[0], r = a[0] % b[0];
                return {q ? Digits{q} : Digits{}, r ? Digits{r} : Digits{}};
            }
            Digits z = a;
            u32 r = divide_small(z, b[0]);
            return {std::move(z), r ? Digits{r} : Digits{}};
        }
        if (compare(a, b) < 0) return {{}, a};
        if (a.size() == 2) {
            u64 x = u64(a[1]) * BASE + a[0];
            u64 y = u64(b[1]) * BASE + b[0];
            Digits r;
            append_carry(r, x % y);
            return {Digits{u32(x / y)}, std::move(r)};
        }
        size_t gap = a.size() - b.size();
        if (gap > 4 && (!a[0] || a[0] == BASE - 1) &&
            all_of(a.begin(), a.begin() + gap - 1, [&](u32 x) { return x == a[0]; })) {
            Digits t = high(a, gap - 1);
            if (a[0]) increment(t);
            auto [q, r] = divide(t, b);
            if (r.empty()) {
                q.insert(q.begin(), gap - 1, 0);
                if (a[0]) {
                    decrement(q);
                    r = b;
                    decrement(r);
                }
                return {std::move(q), std::move(r)};
            }
        }
        u32 norm = u32(BASE / (u64(b.back()) + 1));
        Digits x = a, y = b;
        multiply_small(x, norm); multiply_small(y, norm);
        size_t m = y.size(), q = x.size() - m + 1;
        DivResult qr;
        if (m <= (decimal ? 64 : 240) || q <= (decimal ? 80 : 128)
            || u64(m) * q <= (decimal ? 16384 : FIRIEXP_SIMD_HAS_AVX2() ? 300000 : 4400000)) qr = knuth(std::move(x), y);
        else qr = newton(x, y);
        if (norm != 1) divide_small(qr.second, norm);
        return qr;
    }

    static Digits power_of_two(int bits) {
        Digits result{1}, factor{2};
        while (bits) {
            if (bits & 1) result = multiply(result, factor);
            bits >>= 1;
            if (bits) factor = multiply(factor, factor);
        }
        return result;
    }
};
}

template<class Radix>
class BasicBigInteger {
    using Self = BasicBigInteger;
    using Ref = const Self &;
    using u32 = BigIntegerDetail::u32;
    using u64 = BigIntegerDetail::u64;
    using Ops = BigIntegerDetail::Magnitude<Radix>;
    using Digits = typename Ops::Digits;
    static constexpr u64 BASE = Radix::BASE;
    static constexpr int IO_BASE = Radix::IO_BASE;
    static constexpr char ALPHABET[] = "0123456789abcdefghijklmnopqrstuvwxyz";

    template<class T>
    using UnsignedWide = conditional_t<BigIntegerDetail::wide<T>, BigIntegerDetail::u128, u64>;

    Digits digits;
    bool negative = false;

    struct DigitTable {
        unsigned char values[256]{};
        constexpr DigitTable() {
            for (auto &v : values) v = 36;
            for (int i = 0; i < 10; ++i) values['0' + i] = i;
            for (int i = 0; i < 26; ++i) values['A' + i] = values['a' + i] = 10 + i;
        }
    };

    static bool read8(const char *s, u32 &x) {
        u64 t = 0;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        __builtin_memcpy(&t, s, 8);
#else
        for (int i = 8; i--;) t = t * 256 + (unsigned char)s[i];
#endif
        constexpr u64 k = 0x0101010101010101ULL, high = k * 128;
        if constexpr (IO_BASE == 10) {
            if (((t + 70 * k) | (t - 48 * k)) & high) return false;
            t -= 48 * k;
        } else {
            u64 l = t | (32 * k);
            u64 d = (t + 80 * k) & ~(t + 70 * k);
            u64 h = (l + 31 * k) & ~(l + 25 * k);
            if ((t | ~(d | h)) & high) return false;
            t = (t & (15 * k)) + ((h & high) >> 7) * 9;
        }
        constexpr u32 b = IO_BASE * IO_BASE;
        t = (t * IO_BASE + (t >> 8)) & 0x00ff00ff00ff00ffULL;
        t = t * b + (t >> 16);
        x = (t & 65535) * b * b + ((t >> 32) & 65535);
        return true;
    }

    static int digit_value(char c) {
        static constexpr DigitTable table{};
        return table.values[static_cast<unsigned char>(c)];
    }

    static pair<u32, int> block_size(int base) {
        u32 power = 1;
        int count = 0;
        while (power <= (BASE - 1) / base) { power *= base; ++count; }
        return {power, count};
    }

    template<bool Native>
    [[gnu::always_inline]] bool read(const char *s, size_t n, int base, int width) {
        if constexpr (Native) base = IO_BASE, width = 8;
        digits.reserve((n + width - 1) / width);
        while (n) {
            u32 x = 0;
            size_t k = min(n, size_t(width));
            if (Native && k == 8) {
                if (!read8(s + n - 8, x)) return false;
            } else {
                const auto *t = s + n - k;
                for (size_t i = 0; i < k; ++i) {
                    int d = digit_value(t[i]);
                    if (d >= base) return false;
                    x = x * base + d;
                }
            }
            digits.push_back(x);
            n -= k;
        }
        return true;
    }

    struct Conversion {
        vector<Digits> powers;
        u32 radix;

        void grow() {
            if (powers.empty()) powers.push_back({radix});
            else powers.push_back(Ops::multiply(powers.back(), powers.back()));
        }

        Digits read(const u32 *v, size_t n) {
            Digits z;
            if (n <= 32) {
                z.reserve(n);
                while (n) Ops::multiply_small(z, radix, v[--n]);
            } else {
                size_t k = 0;
                while ((size_t(2) << k) < n) ++k;
                while (powers.size() <= k) grow();
                size_t m = size_t(1) << k;
                z = Ops::multiply(read(v + m, n - m), powers[k]);
                Ops::add(z, read(v, m));
            }
            return z;
        }

        void write(Digits v, Digits &out, int k) {
            if (v.size() <= 48 || k < 0) {
                while (!v.empty()) out.push_back(Ops::divide_small(v, radix));
                return;
            }
            auto qr = Ops::divide(v, powers[k]);
            size_t n = out.size() + (size_t(1) << k);
            write(std::move(qr.second), out, k - 1);
            if (!qr.first.empty()) {
                out.resize(n);
                write(std::move(qr.first), out, k - 1);
            }
        }

        Digits convert(const Digits &v) {
            Digits out;
            out.reserve(v.size() + 1);
            if (v.size() > 48) {
                do grow(); while (2 * powers.back().size() <= v.size() + 1);
            }
            write(v, out, int(powers.size()) - 1);
            return out;
        }
    };

    struct Pairs {
        char data[IO_BASE * IO_BASE][2]{};
        constexpr Pairs() {
            for (int i = 0; i < IO_BASE * IO_BASE; ++i) {
                data[i][0] = ALPHABET[i / IO_BASE];
                data[i][1] = ALPHABET[i % IO_BASE];
            }
        }
    };

    template<bool Native>
    string format(const Digits &v, u32 base, int width) const {
        if constexpr (Native) base = IO_BASE;
        u32 top = v.back();
        int lead = 1;
        if constexpr (Native && IO_BASE == 16) lead = 8 - __builtin_clz(top) / 4;
        else if constexpr (Native) {
            u32 x = top >= 10000 ? top / 10000 : top;
            lead += 4 * (top >= 10000) + (x >= 10) + (x >= 100) + (x >= 1000);
        } else for (u32 t = top; t >= base; t /= base) ++lead;
        string out(negative + lead + (v.size() - 1) * width, '0');
        char *p = out.data() + out.size();
        for (size_t i = 0; i < v.size(); ++i) {
            u32 x = v[i];
            int k = i + 1 == v.size() ? lead : width;
            if constexpr (Native) {
                static constexpr Pairs table;
                for (; k >= 2; k -= 2, x /= base * base) {
                    p -= 2;
                    __builtin_memcpy(p, table.data[x % (base * base)], 2);
                }
            }
            for (; k > 0; --k, x /= base) *--p = ALPHABET[x % base];
        }
        if (negative) out[0] = '-';
        return out;
    }

    BasicBigInteger(Digits value, bool sign) : digits(std::move(value)), negative(sign && !digits.empty()) {}

    Self &add_signed(Ref other, bool sign) {
        if (negative == sign) Ops::add(digits, other.digits);
        else {
            int cmp = Ops::compare(digits, other.digits);
            if (cmp >= 0) Ops::subtract(digits, other.digits);
            else {
                Digits result = other.digits;
                Ops::subtract(result, digits);
                digits = std::move(result);
                negative = sign;
            }
        }
        if (digits.empty()) negative = false;
        return *this;
    }

    static int compare(Ref a, Ref b) {
        if (a.negative != b.negative) return a.negative ? -1 : 1;
        int cmp = Ops::compare(a.digits, b.digits);
        return a.negative ? -cmp : cmp;
    }

public:
    BasicBigInteger() = default;
    template<class T, BigIntegerDetail::EnableIntegral<T> = 0>
    BasicBigInteger(T value) { *this = value; }
    BasicBigInteger(const string &value, int base = IO_BASE) {
        bool ok = assign(value, base);
        assert(ok);
        (void)ok;
    }

    template<class T, BigIntegerDetail::EnableIntegral<T> = 0>
    Self &operator=(T value) {
        digits.clear();
        negative = value < T(0);
        using U = UnsignedWide<T>;
        Ops::append_carry(digits, negative ? U(0) - U(value) : U(value));
        return *this;
    }

    template<class T, BigIntegerDetail::EnableIntegral<T> = 0>
    optional<T> to_integral() const {
        using Limits = numeric_limits<T>;
        if (negative && !Limits::is_signed) return nullopt;
        using U = UnsignedWide<T>;
        U limit = negative ? U(0) - U(Limits::min()) : U(Limits::max());
        U quotient = limit / BASE, remainder = limit % BASE, magnitude = 0;
        for (size_t i = digits.size(); i-- > 0;) {
            if (magnitude > quotient || (magnitude == quotient && digits[i] > remainder)) return nullopt;
            magnitude = magnitude * BASE + digits[i];
        }
        if (!negative) return T(magnitude);
        return magnitude == limit ? Limits::min() : -T(magnitude);
    }

    bool assign(const string &s, int base = IO_BASE) {
        digits.clear();
        negative = false;
        if (base < 2 || base > 36 || s.empty()) return false;
        size_t first = s[0] == '+' || s[0] == '-';
        if (first == s.size()) return false;
        while (first < s.size() && s[first] == '0') ++first;
        if (first == s.size()) return true;
        size_t n = s.size() - first;
        if (base == IO_BASE) {
            if (!read<true>(s.data() + first, n, base, 8)) { digits.clear(); return false; }
        } else if (IO_BASE == 16 && (base & (base - 1)) == 0) {
            int bits = __builtin_ctz(unsigned(base)), filled = 0;
            digits.reserve((n * bits + 31) / 32);
            u64 buffer = 0;
            for (size_t i = s.size(); i-- > first;) {
                int d = digit_value(s[i]);
                if (d >= base) { digits.clear(); return false; }
                buffer |= u64(d) << filled;
                filled += bits;
                if (filled >= 32) {
                    digits.push_back(u32(buffer));
                    buffer >>= 32;
                    filled -= 32;
                }
            }
            if (buffer) digits.push_back(u32(buffer));
        } else {
            auto [p, width] = block_size(base);
            if (!read<false>(s.data() + first, n, base, width)) { digits.clear(); return false; }
            if (digits.size() > 1) digits = Conversion{{}, p}.read(digits.data(), digits.size());
        }
        negative = s[0] == '-';
        return true;
    }

    string to_string(int base = IO_BASE) const {
        assert(2 <= base && base <= 36);
        if (is_zero()) return "0";
        if (IO_BASE == 16 && base != IO_BASE && (base & (base - 1)) == 0) {
            int bits = __builtin_ctz(unsigned(base));
            size_t length = ((digits.size() - 1) * 32 + 32 - __builtin_clz(digits.back()) + bits - 1) / bits;
            string out(size_t(negative) + length, '0');
            if (negative) out[0] = '-';
            size_t j = 0;
            u64 buffer = 0;
            int left = 0;
            for (size_t i = out.size(); i-- > size_t(negative);) {
                if (left < bits && j < digits.size()) {
                    buffer |= u64(digits[j++]) << left;
                    left += 32;
                }
                out[i] = ALPHABET[buffer & (base - 1)];
                buffer >>= bits;
                left -= bits;
            }
            return out;
        }
        if (base == IO_BASE) return format<true>(digits, IO_BASE, 8);
        if (digits.size() == 1) return format<false>(digits, base, 0);
        auto [p, width] = block_size(base);
        return format<false>(Conversion{{}, p}.convert(digits), base, width);
    }

    bool is_zero() const { return digits.empty(); }
    bool is_negative() const { return negative; }
    Self abs() const { return Self(digits, false); }
    Self operator+() const { return *this; }
    Self operator-() const { return Self(digits, !negative); }

    Self &operator+=(Ref other) { return add_signed(other, other.negative); }
    Self &operator-=(Ref other) { return add_signed(other, !other.negative); }
    Self &operator*=(Ref other) {
        bool sign = negative != other.negative;
        digits = Ops::multiply(digits, other.digits);
        negative = sign && !digits.empty();
        return *this;
    }

    static pair<Self, Self> divmod(Ref a, Ref b) {
        auto qr = Ops::divide(a.digits, b.digits);
        return {Self(std::move(qr.first), a.negative != b.negative), Self(std::move(qr.second), a.negative)};
    }

    static pair<Self, Self> floor_divmod(Ref a, Ref b) {
        auto qr = divmod(a, b);
        if (!qr.second.is_zero() && a.negative != b.negative) {
            qr.first -= 1;
            qr.second += b;
        }
        return qr;
    }

    Self &operator/=(Ref other) { return *this = divmod(*this, other).first; }
    Self &operator%=(Ref other) { return *this = divmod(*this, other).second; }

    Self &operator<<=(int bits) {
        assert(bits >= 0);
        if (is_zero() || bits == 0) return *this;
        if constexpr (IO_BASE == 16) {
            Ops::multiply_small(digits, 1u << (bits % 32));
            digits.insert(digits.begin(), bits / 32, 0);
        } else if (bits < 32) Ops::multiply_small(digits, 1u << bits);
        else digits = Ops::multiply(digits, Ops::power_of_two(bits));
        return *this;
    }

    Self &operator>>=(int bits) {
        assert(bits >= 0);
        if (is_zero() || bits == 0) return *this;
        bool discarded = false;
        if constexpr (IO_BASE == 16) {
            size_t drop = min(digits.size(), size_t(bits / 32));
            for (size_t i = 0; i < drop; ++i) discarded |= digits[i] != 0;
            digits.erase(digits.begin(), digits.begin() + drop);
            int shift = bits % 32;
            if (shift) {
                u32 carry = 0, mask = (1u << shift) - 1;
                for (size_t i = digits.size(); i-- > 0;) {
                    u32 next = digits[i] & mask;
                    digits[i] = (digits[i] >> shift) | (carry << (32 - shift));
                    carry = next;
                }
                discarded |= carry != 0;
            }
            Ops::trim(digits);
        } else if (bits < 32) discarded = Ops::divide_small(digits, 1u << bits) != 0;
        else if (u64(bits) >= 27ULL * digits.size()) { digits.clear(); discarded = true; }
        else {
            auto result = Ops::divide(digits, Ops::power_of_two(bits));
            digits = std::move(result.first);
            discarded = !result.second.empty();
        }
        if (negative && discarded) Ops::increment(digits);
        if (digits.empty()) negative = false;
        return *this;
    }

    friend Self operator+(Self a, Ref b) { a += b; return a; }
    friend Self operator-(Self a, Ref b) { a -= b; return a; }
    friend Self operator*(Ref a, Ref b) {
        return Self(Ops::multiply(a.digits, b.digits), a.negative != b.negative);
    }
    friend Self operator/(Ref a, Ref b) { return divmod(a, b).first; }
    friend Self operator%(Ref a, Ref b) { return divmod(a, b).second; }
    friend Self operator<<(Self a, int bits) { a <<= bits; return a; }
    friend Self operator>>(Self a, int bits) { a >>= bits; return a; }
    friend bool operator==(Ref a, Ref b) { return compare(a, b) == 0; }
    friend bool operator!=(Ref a, Ref b) { return compare(a, b) != 0; }
    friend bool operator<(Ref a, Ref b) { return compare(a, b) < 0; }
    friend bool operator<=(Ref a, Ref b) { return compare(a, b) <= 0; }
    friend bool operator>(Ref a, Ref b) { return compare(a, b) > 0; }
    friend bool operator>=(Ref a, Ref b) { return compare(a, b) >= 0; }
    friend pair<Self, Self> divmod(Ref a, Ref b) { return Self::divmod(a, b); }
    friend pair<Self, Self> floor_divmod(Ref a, Ref b) { return Self::floor_divmod(a, b); }
};

using BigInteger = BasicBigInteger<BigIntegerDetail::DecimalRadix>;
using HexBigInteger = BasicBigInteger<BigIntegerDetail::HexRadix>;

#endif

/**
 * @brief 多倍長整数(BigInteger)
 */
