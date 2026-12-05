#ifndef FIRIEXP_LIBRARY_UTIL_BASIC_XORSHIFT_CPP
#define FIRIEXP_LIBRARY_UTIL_BASIC_XORSHIFT_CPP

class xor_shift {
    std::uint32_t x, y, z = 321908594, w = 1234567890;

public:
    using result_type = std::uint32_t;

    xor_shift() : xor_shift(static_cast<result_type>(std::chrono::system_clock::now().time_since_epoch().count())) {}
    explicit xor_shift(std::uint64_t seed)
        : x(static_cast<result_type>(seed)), y(1068246329u ^ static_cast<result_type>(seed >> 32)) {}

    static constexpr result_type min() { return 0; }
    static constexpr result_type max() { return UINT32_MAX; }

    result_type urand() {
        result_type t = x ^ (x << 11);
        x = y;
        y = z;
        z = w;
        w = (w ^ (w >> 19)) ^ (t ^ (t >> 8));
        return w;
    }

    result_type operator()() { return urand(); }

    std::uint64_t urand64() {
        std::uint64_t high = urand();
        return (high << 32) | urand();
    }

    int rand(int n) {
        return rand(0, n);
    }

    int rand(int a, int b) {
        if (a > b) std::swap(a, b);
        std::uint64_t width = std::int64_t(b) - std::int64_t(a) + 1;
        std::uint64_t limit = (std::uint64_t(1) << 32) / width * width;
        std::uint64_t e = urand();
        while (e >= limit) e = urand();
        return static_cast<int>(std::int64_t(a) + std::int64_t(e % width));
    }

    long long rand64(long long a, long long b) {
        if (a > b) std::swap(a, b);
        std::uint64_t span = static_cast<std::uint64_t>(static_cast<__int128>(b) - a);
        std::uint64_t value = urand64();
        if (span != UINT64_MAX) {
            std::uint64_t width = span + 1;
            std::uint64_t threshold = (UINT64_MAX - span) % width;
            while (value < threshold) value = urand64();
            value %= width;
        }
        return static_cast<long long>(static_cast<__int128>(a) + value);
    }
};

/**
 * @brief Xor-Shift
 */

#endif
