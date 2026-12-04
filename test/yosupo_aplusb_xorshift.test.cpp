#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/xorshift.cpp"
#include "../util/basic/xorshift.cpp"

static_assert(is_same_v<xor_shift::result_type, uint32_t>);
static_assert(is_same_v<decltype(declval<xor_shift &>()()), uint32_t>);
static_assert(is_same_v<decltype(declval<xor_shift &>().urand64()), uint64_t>);
static_assert(is_same_v<decltype(declval<xor_shift &>().rand64(0, 1)), long long>);
static_assert(!is_convertible_v<uint64_t, xor_shift>);
static_assert(xor_shift::min() == 0 && xor_shift::max() == UINT32_MAX);

void check_generator() {
    xor_shift zero(0);
    for (uint32_t expected : {0x49960be0u, 0x174d6a06u, 0x7b7543e2u, 0x820c5eccu})
        assert(zero() == expected);
    xor_shift copy = zero;
    for (int i = 0; i < 256; ++i) assert(copy.urand() == zero());

    xor_shift words(23), wide(23);
    for (int i = 0; i < 256; ++i) {
        uint64_t high = words(), low = words();
        assert(wide.urand64() == (high << 32 | low));
    }
    xor_shift upper(uint64_t(1) << 32), lower(0);
    assert(upper.urand64() != lower.urand64());

    constexpr uint64_t zero_output_seed = 0x3fac2539ba7e7434ULL;
    constexpr uint64_t max_output_seed = 0xc7533ad982868b34ULL;
    assert(xor_shift(zero_output_seed)() == xor_shift::min());
    assert(xor_shift(max_output_seed)() == xor_shift::max());
    assert(xor_shift(zero_output_seed).urand64() == 0);
    assert(xor_shift(max_output_seed).urand64() == UINT64_MAX);
    assert(xor_shift(zero_output_seed).rand64(LLONG_MIN, LLONG_MAX) == LLONG_MIN);
    assert(xor_shift(max_output_seed).rand64(LLONG_MAX, LLONG_MIN) == LLONG_MAX);

    xor_shift rng(97), replay(97);
    vector<int> original(64);
    iota(original.begin(), original.end(), 0);
    auto a = original, b = original;
    shuffle(a.begin(), a.end(), rng);
    shuffle(b.begin(), b.end(), replay);
    assert(a == b && rng() == replay());
    sort(a.begin(), a.end());
    assert(a == original);

    xor_shift timed;
    copy = timed;
    assert(timed.urand() == copy());
}

int reference(xor_shift &rng, int a, int b) {
    if (a > b) swap(a, b);
    uint64_t width = int64_t(b) - int64_t(a) + 1;
    uint64_t buckets = (uint64_t(1) << 32) / width;
    for (;;) {
        uint64_t raw = rng.urand(), bucket = raw / width;
        if (bucket < buckets)
            return int(int64_t(a) + int64_t(raw - bucket * width));
    }
}

void check_int_ranges() {
    xor_shift rng(41), raw = rng;
    vector<int> endpoints{INT_MIN, INT_MIN + 1, -2000000000, -1, 0, 1, 7, 2000000000, INT_MAX};
    for (int n : endpoints) for (int i = 0; i < 1000; ++i) {
        int value = rng.rand(n);
        assert(min(0, n) <= value && value <= max(0, n));
        assert(value == reference(raw, 0, n));
    }
    for (int a : endpoints) for (int b : endpoints) for (int i = 0; i < 1000; ++i) {
        int value = rng.rand(a, b);
        assert(min(a, b) <= value && value <= max(a, b));
        assert(value == reference(raw, a, b));
    }
    mt19937 bounds(46);
    for (int i = 0; i < 10000; ++i) {
        int a = int(int64_t(bounds()) + INT_MIN), b = int(int64_t(bounds()) + INT_MIN);
        int value = rng.rand(a, b);
        assert(min(a, b) <= value && value <= max(a, b));
        assert(value == reference(raw, a, b));
    }
    assert(rng.urand() == raw.urand());
}

long long reference64(xor_shift &raw, long long a, long long b) {
    if (a > b) swap(a, b);
    const __int128 width = static_cast<__int128>(b) - a + 1;
    const __int128 space = static_cast<__int128>(1) << 64;
    const __int128 first = space - (space / width) * width;
    for (;;) {
        __int128 word = static_cast<__int128>(raw()) << 32;
        word += raw();
        if (word >= first) return static_cast<long long>(a + word - (word / width) * width);
    }
}

void check_long_long_ranges() {
    xor_shift rng(0x3fac2539ba7e7434ULL), raw = rng;
    assert(rng.rand64(-3, 3) == reference64(raw, -3, 3));
    vector<long long> endpoints{LLONG_MIN, LLONG_MIN + 1, -5000000000LL, -1, 0, 1,
                                5000000000LL, LLONG_MAX - 1, LLONG_MAX};
    for (long long a : endpoints) for (long long b : endpoints) for (int i = 0; i < 100; ++i) {
        long long value = rng.rand64(a, b);
        assert(min(a, b) <= value && value <= max(a, b));
        assert(value == reference64(raw, a, b));
    }
    assert(rng() == raw());
}

int main() {
    check_generator();
    check_int_ranges();
    check_long_long_ranges();
}
