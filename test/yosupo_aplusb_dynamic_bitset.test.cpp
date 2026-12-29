#define STANDALONE

#include <algorithm>
#include <cassert>
#include <limits>
#include <numeric>
#include <random>
#include <vector>
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../datastructure/bitset/dynamic_bitset.cpp"
#include "bitset_shift_xor_self_check.cpp"

inline vector<int> to_vec(const DynamicBitset &bs) {
    vector<int> res(bs.size());
    for (int i = 0; i < bs.size(); ++i) res[i] = bs.test(i);
    return res;
}

inline int brute_find_first(const vector<int> &a) {
    for (int i = 0; i < (int)a.size(); ++i) if (a[i]) return i;
    return -1;
}

inline int brute_find_last(const vector<int> &a) {
    for (int i = (int)a.size() - 1; i >= 0; --i) if (a[i]) return i;
    return -1;
}

inline int brute_find_next(const vector<int> &a, int k) {
    for (int i = k + 1; i < (int)a.size(); ++i) if (a[i]) return i;
    return -1;
}

inline int brute_find_prev(const vector<int> &a, int k) {
    for (int i = k - 1; i >= 0; --i) if (a[i]) return i;
    return -1;
}

inline vector<int> shifted_left(const vector<int> &a, int s) {
    vector<int> res(a.size());
    if (s >= (int)a.size()) return res;
    for (int i = 0; i + s < (int)a.size(); ++i) res[i + s] = a[i];
    return res;
}

inline vector<int> shifted_right(const vector<int> &a, int s) {
    vector<int> res(a.size());
    if (s >= (int)a.size()) return res;
    for (int i = s; i < (int)a.size(); ++i) res[i - s] = a[i];
    return res;
}

inline void verify_state(const DynamicBitset &bs, const vector<int> &a) {
    assert(bs.size() == (int)a.size());
    assert(bs.empty() == a.empty());
    assert(to_vec(bs) == a);
    for (int i = 0; i < bs.size(); i += 64) {
        unsigned long long expected = 0;
        for (int j = i; j < min(i + 64, bs.size()); ++j)
            if (a[j]) expected |= 1ULL << (j - i);
        assert(bs.word(i / 64) == expected);
    }

    int cnt = 0;
    for (int x : a) cnt += x;
    assert(bs.count() == cnt);
    assert(bs.any() == (cnt != 0));
    assert(bs.none() == (cnt == 0));
    assert(bs.all() == (cnt == (int)a.size()));
    assert(bs.find_first() == brute_find_first(a));
    assert(bs.find_last() == brute_find_last(a));
    for (int i = 0; i <= (int)a.size(); ++i) {
        assert(bs.find_next(i - 1) == brute_find_next(a, i - 1));
        assert(bs.find_prev(i) == brute_find_prev(a, i));
    }
}

inline void deterministic_check() {
    vector<int> sizes = {0, 1, 2, 63, 64, 65, 127, 128, 129};
    for (int n : sizes) {
        DynamicBitset zero(n), one(n, true);
        verify_state(zero, vector<int>(n, 0));
        verify_state(one, vector<int>(n, 1));

        vector<int> base(n);
        for (int i = 0; i < n; ++i) base[i] = (i % 3) == 1;
        DynamicBitset bs(n);
        for (int i = 0; i < n; ++i) if (base[i]) bs.set(i);
        verify_state(bs, base);

        DynamicBitset flipped = bs;
        flipped.flip();
        vector<int> flip_base = base;
        for (int &x : flip_base) x ^= 1;
        verify_state(flipped, flip_base);

        vector<int> shifts = {numeric_limits<int>::min(), -1, 0, 1, 2, 31, 32, 63, 64, 65,
                              max(0, n - 1), n, n + 1, n + 7, numeric_limits<int>::max()};
        for (int s : shifts) {
            DynamicBitset left = bs;
            left <<= s;
            verify_state(left, shifted_left(base, max(0, s)));

            DynamicBitset right = bs;
            right >>= s;
            verify_state(right, shifted_right(base, max(0, s)));
            verify_state(bs << s, to_vec(left));
            verify_state(bs >> s, to_vec(right));
            verify_state(DynamicBitset(bs) << s, to_vec(left));
            verify_state(DynamicBitset(bs) >> s, to_vec(right));
            verify_state(bs, base);
        }

        DynamicBitset all(n, true);
        DynamicBitset mix = bs;
        DynamicBitset x = mix & all;
        verify_state(x, base);

        DynamicBitset y = mix | all;
        verify_state(y, vector<int>(n, 1));

        DynamicBitset z = mix ^ all;
        vector<int> xor_base = base;
        for (int &v : xor_base) v ^= 1;
        verify_state(z, xor_base);
        verify_state(DynamicBitset(bs) & all, base);
        verify_state(DynamicBitset(bs) | all, vector<int>(n, 1));
        verify_state(DynamicBitset(bs) ^ all, xor_base);
        verify_state(bs & bs, base);
        verify_state(bs | bs, base);
        verify_state(bs ^ bs, vector<int>(n, 0));
        verify_state(bs, base);
        verify_state(mix, base);
        verify_state(all, vector<int>(n, 1));
    }
}

inline void xor_from_word_check() {
    for (int n : {0, 1, 64, 65, 511, 512, 513, 577}) {
        DynamicBitset left(n), right(n);
        for (int i = 0; i < n; ++i) {
            left.assign(i, i % 3 == 0);
            right.assign(i, i % 5 != 0);
        }
        for (int first = 0; first <= (n + 63) / 64; ++first) {
            for (bool self : {false, true}) {
                auto actual = left;
                auto expected = to_vec(left);
                for (int i = first * 64; i < n; ++i) expected[i] ^= (self ? left : right).test(i);
                auto &result = actual.xor_from_word(self ? actual : right, first);
                assert(&result == &actual);
                verify_state(actual, expected);
            }
        }
    }
}

inline void random_check() {
    mt19937 rng(0);
    for (int tc = 0; tc < 400; ++tc) {
        int n = rng() % 260;
        DynamicBitset bs(n), other(n);
        vector<int> a(n, 0), b(n, 0);
        for (int step = 0; step < 200; ++step) {
            int op = rng() % 12;
            if (op == 0 && n > 0) {
                int k = rng() % n;
                bs.set(k);
                a[k] = 1;
            } else if (op == 1 && n > 0) {
                int k = rng() % n;
                bs.reset(k);
                a[k] = 0;
            } else if (op == 2 && n > 0) {
                int k = rng() % n;
                bs.flip(k);
                a[k] ^= 1;
            } else if (op == 3 && n > 0) {
                int k = rng() % n;
                int x = rng() & 1;
                bs.assign(k, x);
                a[k] = x;
            } else if (op == 4) {
                bs.reset();
                fill(a.begin(), a.end(), 0);
            } else if (op == 5) {
                bs.set();
                fill(a.begin(), a.end(), 1);
            } else if (op == 6) {
                bs.flip();
                for (int &x : a) x ^= 1;
            } else if (op == 7) {
                for (int i = 0; i < n; ++i) {
                    int x = (rng() >> (i & 7)) & 1;
                    other.assign(i, x);
                    b[i] = x;
                }
            } else if (op == 8) {
                DynamicBitset cur = bs;
                cur &= other;
                vector<int> expect(n);
                for (int i = 0; i < n; ++i) expect[i] = a[i] & b[i];
                verify_state(cur, expect);
            } else if (op == 9) {
                DynamicBitset cur = bs;
                cur |= other;
                vector<int> expect(n);
                for (int i = 0; i < n; ++i) expect[i] = a[i] | b[i];
                verify_state(cur, expect);
            } else if (op == 10) {
                DynamicBitset cur = bs;
                cur ^= other;
                vector<int> expect(n);
                for (int i = 0; i < n; ++i) expect[i] = a[i] ^ b[i];
                verify_state(cur, expect);
            } else {
                int s = n == 0 ? 0 : rng() % (n + 8);
                if (rng() & 1) {
                    bs <<= s;
                    a = shifted_left(a, s);
                } else {
                    bs >>= s;
                    a = shifted_right(a, s);
                }
            }
            verify_state(bs, a);
            verify_state(other, b);
        }
    }
}

inline void check_shift_or(DynamicBitset &bs, vector<int> &a, int s, bool left) {
    DynamicBitset expected = bs;
    if (left) expected |= expected << s;
    else expected |= expected >> s;
    vector<int> before = a;
    if (s > 0 && s < (int)a.size()) {
        for (int i = 0; i + s < (int)a.size(); ++i) {
            if (left) a[i + s] |= before[i];
            else a[i] |= before[i + s];
        }
    }
    auto &result = left ? bs.or_shift_left(s) : bs.or_shift_right(s);
    assert(&result == &bs);
    assert(to_vec(bs) == a && to_vec(expected) == a);
    assert(bs.count() == accumulate(a.begin(), a.end(), 0));
}

inline void shift_or_check() {
    for (int n = 0; n <= 10; ++n) {
        for (int mask = 0; mask < (1 << n); ++mask) {
            for (int s = -1; s <= n + 1; ++s) {
                for (bool left : {false, true}) {
                    DynamicBitset bs(n);
                    vector<int> a(n);
                    for (int i = 0; i < n; ++i) {
                        a[i] = (mask >> i) & 1;
                        bs.assign(i, a[i]);
                    }
                    check_shift_or(bs, a, s, left);
                }
            }
        }
    }
    mt19937 rng(134);
    for (int n : {0, 1, 63, 64, 65, 127, 128, 129, 513}) {
        for (int rep = 0; rep < 100; ++rep) {
            DynamicBitset bs(n);
            vector<int> a(n);
            for (int i = 0; i < n; ++i) {
                a[i] = (rng() % 7 == 0);
                bs.assign(i, a[i]);
            }
            for (int s : {-1, 0, 1, 63, 64, 65, n - 1, n, n + 1}) {
                for (bool left : {false, true}) {
                    auto copy = bs;
                    auto values = a;
                    check_shift_or(copy, values, s, left);
                }
            }
            for (int step = 0; step < 100; ++step) {
                if (step % 7 == 0) {
                    for (int i = 0; i < n; ++i) {
                        a[i] = (rng() % 17 == 0);
                        bs.assign(i, a[i]);
                    }
                }
                check_shift_or(bs, a, (int)(rng() % (n + 3)) - 1, step & 1);
            }
        }
    }
    for (int rep = 0; rep < 100; ++rep) {
        DynamicBitset reachable(1001);
        vector<int> dp(1001);
        reachable.set(0);
        dp[0] = 1;
        for (int step = 0; step < 100; ++step) {
            int w = rng() % 130;
            for (int sum = 1000; sum >= w; --sum) dp[sum] |= dp[sum - w];
            reachable.or_shift_left(w);
            assert(to_vec(reachable) == dp);
        }
    }
}

inline void check_wide_shift() {
    mt19937_64 rng(7361);
    for (int words : {15, 16, 17, 23, 24, 25, 31, 32, 33, 63, 64, 65,
                      127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138}) {
        for (int pad : {0, 1, 37}) {
            int n = 64 * words - pad;
            DynamicBitset bits(n);
            for (int i = 0; i < n; ++i) bits.assign(i, rng() & 1);
            for (int block : {0, 1, 3, 8}) {
                for (int rem = 0; rem < 64; ++rem) {
                    int s = 64 * block + rem;
                    for (bool left : {false, true}) {
                        DynamicBitset shifted = bits, joined = bits, parity = bits;
                        if (left) {
                            shifted <<= s;
                            joined.or_shift_left(s);
                            parity.xor_shift_left(s);
                        } else {
                            shifted >>= s;
                            joined.or_shift_right(s);
                            parity.xor_shift_right(s);
                        }
                        int count = 0;
                        for (int i = 0; i < n; ++i) {
                            int j = left ? i - s : i + s;
                            bool value = 0 <= j && j < n && bits.test(j);
                            count += value;
                            assert(shifted.test(i) == value);
                            assert(joined.test(i) == (value || bits.test(i)));
                            assert(parity.test(i) == (value != bits.test(i)));
                        }
                        assert(shifted.count() == count);
                        if (pad) {
                            assert(!(joined.word(words - 1) >> (64 - pad)));
                            assert(!(parity.word(words - 1) >> (64 - pad)));
                        }
                    }
                }
            }
        }
    }
}

inline void check_assign() {
    for (int n : {1, 31, 63, 64, 65, 128, 129, 511, 512, 513}) {
        for (int fill = 0; fill <= 1; ++fill) {
            DynamicBitset bs(n, fill);
            vector<int> ref(n, fill);
            for (int pass = 0; pass < 6; ++pass) {
                for (int k = 0; k < n; ++k) {
                    int i = (pass & 1) ? n - 1 - k : k;
                    bool bit = pass < 2 ? fill : pass < 4 ? (i & 1) : pass == 5;
                    bs.assign(i, bit);
                    ref[i] = bit;
                    assert(bs.test(i) == bit);
                }
                verify_state(bs, ref);
            }
        }
    }
}

int main() {
    check_assign();
    check_wide_shift();
    static_assert(dynamic_bitset_detail::word_count(0) == 0);
    static_assert(dynamic_bitset_detail::word_count(63) == 1);
    static_assert(dynamic_bitset_detail::word_count(64) == 1);
    static_assert(dynamic_bitset_detail::word_count(65) == 2);
    static_assert(dynamic_bitset_detail::word_count(numeric_limits<int>::max() - 63) == 33554431);
    static_assert(dynamic_bitset_detail::word_count(numeric_limits<int>::max()) == 33554432);
    for (int n = 0; n <= 10; ++n) check_shift_xor(DynamicBitset(n));
    for (int n : {63, 64, 65, 127, 128, 129, 511, 512, 513, 8193}) check_shift_xor(DynamicBitset(n));
    mt19937 rng(329);
    for (int i = 0; i < 16; ++i) check_shift_xor(DynamicBitset(11 + rng() % 2048));
    check_subset_sum_parity(DynamicBitset(257));
    deterministic_check();
    xor_from_word_check();
    random_check();
    shift_or_check();

}
