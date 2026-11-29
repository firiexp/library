#include <algorithm>
#include <cstdlib>
#include <limits>
#include <random>
#include <vector>

template<class B>
void check_shift_xor_update(const B &initial, const std::vector<int> &bits, int s, bool left) {
    B actual = initial, reference = initial;
    B &result = left ? actual.xor_shift_left(s) : actual.xor_shift_right(s);
    if (left) reference ^= reference << s;
    else reference ^= reference >> s;

    int n = initial.size();
    int shift = std::clamp(s, 0, n), count = 0;
    for (int i = 0; i < n; ++i) {
        int shifted = left ? (i >= shift && bits[i - shift]) : (i < n - shift && bits[i + shift]);
        int expected = bits[i] ^ shifted;
        if (actual.test(i) != expected || reference.test(i) != expected) std::abort();
        count += expected;
    }
    if (&result != &actual || actual.count() != count) std::abort();
}

template<class B>
void check_shift_xor(B initial) {
    int n = initial.size();
    std::vector<int> bits(n);
    if (n <= 10) {
        for (int mask = 0; mask < (1 << n); ++mask) {
            for (int i = 0; i < n; ++i) {
                bits[i] = (mask >> i) & 1;
                initial.assign(i, bits[i]);
            }
            for (int s = -1; s <= n + 1; ++s) {
                for (bool left : {false, true}) check_shift_xor_update(initial, bits, s, left);
            }
        }
        return;
    }

    std::mt19937 rng(329 + n);
    for (int rep = 0; rep < 24; ++rep) {
        for (int i = 0; i < n; ++i) {
            bits[i] = rng() & 1;
            initial.assign(i, bits[i]);
        }
        for (int s : {std::numeric_limits<int>::min(), -1, 0, 1, 63, 64, 65, n / 2, n - 1,
                      n, n + 1, std::numeric_limits<int>::max(), int(rng() % n)}) {
            for (bool left : {false, true}) check_shift_xor_update(initial, bits, s, left);
        }
    }
}

template<class B>
void check_subset_sum_parity(B sums) {
    int n = sums.size();
    std::vector<int> parity(n);
    sums.set(0);
    parity[0] = 1;
    for (int w : {1, 1, 63, 64, 65, 65, 2, 0, 7, 0}) {
        sums.xor_shift_left(w);
        for (int i = n - 1; i >= w; --i) parity[i] ^= parity[i - w];
        for (int i = 0; i < n; ++i) {
            if (sums.test(i) != parity[i]) std::abort();
        }
    }
}
