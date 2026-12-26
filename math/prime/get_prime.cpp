#ifndef FIRIEXP_LIBRARY_MATH_PRIME_GET_PRIME_CPP
#define FIRIEXP_LIBRARY_MATH_PRIME_GET_PRIME_CPP

#include "../../util/internal/simd.cpp"

struct PrimeWheelSieve {
    inline static constexpr int wheel[8]  = {4, 2, 4, 2, 4, 6, 2, 6};
    inline static constexpr int wheel2[8] = {7, 11, 13, 17, 19, 23, 29, 31};
    inline static constexpr int wheel_sum[30] = {
        0, 0, 0, 0, 0, 0, 1, 1, 1, 1,
        2, 2, 3, 3, 3, 3, 4, 4, 5, 5,
        5, 5, 6, 6, 6, 6, 6, 6, 7, 7
    };
    inline static constexpr int off64[64] = {
          0,  4,  6, 10, 12, 16, 22, 24,
         30, 34, 36, 40, 42, 46, 52, 54,
         60, 64, 66, 70, 72, 76, 82, 84,
         90, 94, 96,100,102,106,112,114,
        120,124,126,130,132,136,142,144,
        150,154,156,160,162,166,172,174,
        180,184,186,190,192,196,202,204,
        210,214,216,220,222,226,232,234
    };

    static constexpr int f(long long n) {
        if (n < 7) return 0;
        long long t = (n - 1) / 30 * 8 + wheel_sum[(n - 1) % 30];
        assert(t <= numeric_limits<int>::max());
        return int(t);
    }

    static int g0(int n) {
        assert(0 <= n && n < f(numeric_limits<int>::max()));
        return (n >> 3) * 30 + wheel2[n & 7];
    }

    static int f0(int n) { return f(n) - 1; }
    static int g(int n) {
        assert(n > 0);
        return g0(n - 1);
    }

    int count = 0;
    vector<int> primes;
    vector<int> picked;

private:
    using Word = unsigned long long;

    template<int from, int to, int period>
    struct Filter {
        unsigned char data[period];
        constexpr Filter() : data{} {
            for (auto &x : data) x = 255;
            for (int i = from; i < to; ++i) {
                int p = wheel2[i];
                for (int q : wheel2) {
                    int t = f(p * q) - 1;
                    for (int j = (t >> 3) % p; j < period; j += p) data[j] &= ~(1 << (t & 7));
                }
            }
        }
    };

    static void reset(unsigned char *s, int l, int n) {
        constexpr int p = 7 * 11 * 13 * 17, q = 19 * 23 * 29;
        static constexpr Filter<0, 4, p> f;
        static constexpr Filter<4, 7, q> g;
        int i = l % p, j = l % q;
        while (n > 0) {
            int len = min(n, min(p - i, q - j));
            int k = 0;
            for (; k + 8 <= len; k += 8) {
                Word x, y;
                __builtin_memcpy(&x, f.data + i + k, 8);
                __builtin_memcpy(&y, g.data + j + k, 8);
                x &= y;
                __builtin_memcpy(s + k, &x, 8);
            }
            for (; k < len; ++k) s[k] = f.data[i + k] & g.data[j + k];
            if ((i += len) == p) i = 0;
            if ((j += len) == q) j = 0;
            s += len;
            n -= len;
        }
    }

    struct Strike {
        unsigned short p, pos[8]{};

        explicit Strike(int p) : p(p) {}

        void start(unsigned char *s, int base, int len) {
            int i = f(p) - 1;
            int q = p;
            for (int j = 0; j < 8; ++j) {
                int t = f(1LL * p * q) - 1;
                int k = (t >> 3) - base;
                assert(k >= 0);
                for (; k < len; k += p) s[k] &= ~(1 << (t & 7));
                assert(0 <= k - len && k - len < p);
                pos[t & 7] = k - len;
                q += wheel[(i + j) & 7];
            }
        }

        void cross(unsigned char *s, int len) {
            int r = 0, step = p;
            int a = pos[0], b = pos[1], c = pos[2], d = pos[3];
            int e = pos[4], f = pos[5], g = pos[6], h = pos[7];
            for (; r <= len - step; r += step) {
                auto *v = s + r;
                v[a] &= 254;
                v[b] &= 253;
                v[c] &= 251;
                v[d] &= 247;
                v[e] &= 239;
                v[f] &= 223;
                v[g] &= 191;
                v[h] &= 127;
            }
            for (int j = 0; j < 8; ++j) {
                assert(pos[j] < step);
                int i = pos[j] + r;
                unsigned take = -unsigned(i < len);
                s[(i & take) | (len & ~take)] &= ~(1 << j);
                pos[j] = int(i + (step & take)) - len;
            }
        }
    };

    static Word load(const unsigned char *s) {
        Word x = 0;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        __builtin_memcpy(&x, s, 8);
#else
        for (int j = 7; j >= 0; --j) x = (x << 8) | s[j];
#endif
        return x;
    }

#if FIRIEXP_HAS_X86_SIMD
    __attribute__((target("popcnt,bmi2")))
    void sample(const unsigned char *s, int n, int base, int a, long long &next, vector<int> &out) {
        for (int i = 0; i < n; i += 8) {
            Word x = load(s + i);
            int end = count + __builtin_popcountll(x);
            for (; next < end; next += a) {
                Word bit = __builtin_ia32_pdep_di(1ULL << (next - count), x);
                out.push_back(base + i * 30 + off64[__builtin_ctzll(bit)]);
            }
            count = end;
        }
    }
#endif

    void build(int M, vector<int> &out, int a, int b) {
        if (M < 2) return;
        if (M < 251) {
            static constexpr int primes0[] = {
                2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61,
                67, 71, 73, 79, 83, 89, 97, 101, 103, 107, 109, 113, 127, 131, 137,
                139, 149, 151, 157, 163, 167, 173, 179, 181, 191, 193, 197, 199,
                211, 223, 227, 229, 233, 239, 241
            };
            if (M < 7) count = 1 + (M >= 3) + (M >= 5);
            else count = upper_bound(primes0, std::end(primes0), M) - primes0;
            if (a == 1 && b < count) out.assign(primes0 + b, primes0 + count);
            else for (long long i = b; i < count; i += a) out.push_back(primes0[i]);
            return;
        }
        int cap = int(M / (std::log(double(M)) - 1.14));
        if (cap > b) out.reserve((cap - b - 1) / a + 1);
        long long next = b;
        for (int p : {2, 3, 5}) {
            if (count++ == next) {
                out.push_back(p);
                next += a;
            }
        }
        int bits = f(M), bytes = (bits + 7) >> 3;
        int root = int(std::sqrt(double(M))), small = f(root);
        int block = max(32768, (root + 7) & ~7);
        vector<unsigned char> buf(min(bytes, block) + 8);
        auto *s = buf.data();
        vector<Strike> active;
        if (bytes > block) active.reserve(int(root / (std::log(double(root)) - 1.25)));
        bool all = a == 1 && b == 0;
#if FIRIEXP_HAS_X86_SIMD
        bool fast = !all && FIRIEXP_SIMD_HAS_BMI2() && FIRIEXP_SIMD_HAS_POPCNT();
#endif
        int used = 0;
        for (int l = 0; l < bytes; l += block) {
            int len = min(bytes - l, block);
            int n = (len + 7) >> 3;
            reset(s, l, len);
            if (!l) {
                s[0] |= 127;
                for (int i = 7; i < small; ++i) {
                    if (!(s[i >> 3] >> (i & 7) & 1)) continue;
                    int p = g0(i);
                    Strike t(p);
                    if ((p * p - 7) / 30 < len) {
                        t.start(s, 0, len);
                        ++used;
                    }
                    if (len < bytes) active.push_back(t);
                }
            } else {
                for (int j = 0; j < used; ++j) active[j].cross(s, len);
                while (used < int(active.size())) {
                    int p = active[used].p;
                    if ((p * p - 7) / 30 >= l + len) break;
                    active[used++].start(s, l, len);
                }
            }
            if (l + len == bytes) {
                if (bits & 7) s[len - 1] &= (1 << (bits & 7)) - 1;
                fill_n(s + len, 7, 0);
            }
#if FIRIEXP_HAS_X86_SIMD
            if (fast) {
                sample(s, len, l * 30 + 7, a, next, out);
                continue;
            }
#endif
            for (int w = 0; w < n; ++w) {
                Word x = load(s + 8 * w);
                int base = l * 30 + 240 * w + 7;
                if (all) {
                    while (x) {
                        out.push_back(base + off64[__builtin_ctzll(x)]);
                        x &= x - 1;
                    }
                } else {
                    int end = count + __builtin_popcountll(x);
                    for (; next < end; next += a) {
                        while (count < next) {
                            x &= x - 1;
                            ++count;
                        }
                        out.push_back(base + off64[__builtin_ctzll(x)]);
                    }
                    count = end;
                }
            }
        }
        if (all) count = out.size();
    }

public:
    PrimeWheelSieve(int M) { build(M, primes, 1, 0); }

    PrimeWheelSieve(int M, int a, int b) {
        assert(a >= 1 && b >= 0);
        build(M, picked, a, b);
    }
};

inline vector<int> get_prime(int n) {
    return PrimeWheelSieve(n).primes;
}

#endif

/**
 * @brief 素数列挙
 */
