#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../math/integer/biginteger_shift.cpp"

#ifdef __SIZEOF_INT128__
using CheckInt = __int128;
#else
using CheckInt = long long;
#endif

inline string native_string(CheckInt value, int base) {
    if (value == 0) return "0";
    bool negative = value < 0;
    if (negative) value = -value;
    string result;
    while (value) {
        int digit = value % base;
        result.push_back(char(digit < 10 ? '0' + digit : 'a' + digit - 10));
        value /= base;
    }
    if (negative) result.push_back('-');
    reverse(result.begin(), result.end());
    return result;
}

template<class BI> inline void check_small(int base) {
    mt19937_64 rng(314159);
#ifdef __SIZEOF_INT128__
    vector<long long> values{numeric_limits<long long>::min(), numeric_limits<long long>::max(), 0, 1, -1, 99999999, 100000000,
                            4294967295LL, 4294967296LL, -4294967296LL};
    for (int i = 0; i < 1500; ++i) values.push_back((long long)(rng() >> 3) - (1LL << 60));
#else
    vector<long long> values{0, 1, -1, 99999999, 100000000};
    for (int i = 0; i < 1500; ++i) values.push_back((long long)(rng() % 200000001) - 100000000);
#endif
    for (size_t i = 0; i < values.size(); ++i) {
        CheckInt x = values[i], y = values[(i * 61 + 3) % values.size()];
        BI a(values[i]), b((long long)y);
        auto check = [&](const BI &value, CheckInt expected) {
            assert(value.to_string(base) == native_string(expected, base));
        };
        check(a + b, x + y);
        check(a - b, x - y);
        check(a * b, x * y);
        BI alias = a;
        alias += alias; check(alias, x + x);
        alias = a; alias -= alias; check(alias, 0);
        alias = a; alias *= alias; check(alias, x * x);
        assert((a < b) == (x < y));
        assert((a == b) == (x == y));
        if (y) {
            auto qr = divmod(a, b);
            check(qr.first, x / y); check(qr.second, x % y);
            CheckInt q = x / y, r = x % y;
            if (r && ((x < 0) != (y < 0))) { --q; r += y; }
            qr = floor_divmod(a, b);
            check(qr.first, q); check(qr.second, r);
        }
        if (x) {
            alias = a; alias /= alias; check(alias, 1);
            alias = a; alias %= alias; check(alias, 0);
        }
        for (int shift : {0, 1, 26, 27, 31, 32, 33, 63}) {
            if (sizeof(CheckInt) == 8 && shift > 31) continue;
            CheckInt power = CheckInt(1) << shift;
            check(a << shift, x * power);
            CheckInt expected = x / power - (x < 0 && x % power != 0);
            check(a >> shift, expected);
            BI temp = a;
            auto& left = (temp <<= shift);
            assert(&left == &temp);
            check(temp, x * power);
            auto& right = (temp >>= shift);
            assert(&right == &temp && temp == a);
            temp >>= shift;
            check(temp, expected);
        }
        check(a >> 1000000, x < 0 ? -1 : 0);
        if (i < 20) for (int radix = 2; radix <= 36; ++radix) {
            string s = native_string(x, radix);
            assert(a.to_string(radix) == s);
            assert(BI(s, radix) == a);
        }
    }
    for (string s : {"", "+", "-", "12?3", " 1", "1 ", "--1", "-00?1234567890123456", "+z00000001"}) {
        BI value(42);
        assert(!value.assign(s));
        assert(value.is_zero() && !value.is_negative());
    }
    for (string s : {"0", "-0", "+0000"}) {
        BI value(s);
        assert(value.is_zero() && !value.is_negative());
    }
}

template<class BI> inline void check_large(int base) {
    mt19937_64 rng(271828);
    auto random_value = [&](int limbs, int leading) {
        string s(8 * limbs, '0');
        for (char &c : s) c = "0123456789abcdef"[rng() % base];
        s[0] = "0123456789abcdef"[leading];
        return BI(s, base);
    };
    auto check = [&](const BI &b, const BI &q, const BI &r) {
        BI a = b * q + r;
        for (int signs = 0; signs < 4; ++signs) {
            BI dividend = signs & 1 ? -a : a;
            BI divisor = signs & 2 ? -b : b;
            auto qr = divmod(dividend, divisor);
            assert(qr.first == (((signs & 1) != ((signs >> 1) & 1)) ? -q : q));
            assert(qr.second == (signs & 1 ? -r : r));
        }
    };
    vector<pair<int, int>> sizes{{2, 5}, {63, 130}, {64, 129}, {65, 128},
        {511, 513}, {512, 513}, {513, 512}, {513, 513}, {1024, 512},
        {1024, 513}, {1025, 1025}, {513, 2000}, {4000, 65}, {2049, 2}, {700, 3300},
        {4097, 79}, {4097, 80}, {4097, 127}, {4097, 128}, {8193, 5461}};
    for (auto [m, n] : sizes) {
        for (int leading : {1, base / 2, base - 1}) {
            BI b = random_value(m, leading), q = random_value(n, base - 1);
            check(b, q, BI(0));
            check(b, q, BI(1));
            check(b, q, b - 1);
        }
    }
    for (int n : {65, 127, 128, 129, 255, 256, 257, 511, 512, 513, 1025}) {
        BI power("1" + string(8 * n, '0'), base);
        for (int delta : {-1, 0, 1}) {
            BI b = power + delta;
            check(b, power - 1, b - 1);
        }
    }
    for (int n : {4, 5, 6, 157, 701}) {
        BI scale("1" + string(8 * n, '0'), base);
        for (int leading : {1, base - 1}) {
            BI divisor = random_value(n + 2, leading);
            check(divisor, 2 * scale, 0);
            check(divisor, 2 * scale - 1, divisor - 1);
            check(divisor, 2 * scale, scale);
            check(divisor, 2 * scale, scale - 1);
        }
    }
    BI half("1" + string(24, '0'), base);
    half = half / 2 + 1;
    check(half, 1, half - 1);
    check(half - 2, half * 2 - 3, half - 3);
    for (int n : {79, 80, 128, 255, 256, 447, 448, 449, 639, 640, 641, 895, 896, 897}) {
        string high(8 * n, "0123456789abcdef"[base - 1]);
        BI x(high);
        --high.back();
        assert((x * x).to_string() == high + string(8 * n - 1, '0') + "1");
    }
    BI power("1" + string(8 * 2048, '0'), base);
    BI b = (power + 1) * (power * power + 1);
    check(b, 2 * (power - 1), BI(0));
    check(b, 2 * (power - 1), b - 1);
    for (int m : {4095, 4096, 5500}) {
        BI divisor = random_value(m, 1);
        int step = (m + 1) / 2;
        BI block_base("1" + string(8 * step, '0'), base);
        BI sparse = (block_base - 1) * block_base * block_base + 1;
        check(divisor, sparse, BI(0));
        check(divisor, random_value((m == 5500 ? 5 : 3) * step + 7, base - 1), divisor - 1);
    }
    BI a = random_value(1400, base - 1);
    for (int shift : {31, 32, 33, 1000, 17000}) {
        BI scaled = a << shift;
        assert((scaled >> shift) == a);
        assert((-scaled >> shift) == -a);
        assert(((-scaled - 1) >> shift) == -a - 1);
    }
}

template<int Base> inline void check_cyclic() {
    using Ops = BigIntegerDetail::Magnitude<Base>;
    using Digits = typename Ops::Digits;
    for (size_t size : {2, 128, 65536}) {
        Digits a(size, static_cast<unsigned int>(Ops::BASE - 1));
        BigIntegerDetail::Spectrum x, y;
        assert(Ops::transform(a, a, size, x, y, true).empty());
        assert(Ops::cyclic_difference(a, Digits{}, size).empty());
        --a[0];
        assert(Ops::transform(a, a, size, x, y, true) == Digits{1});
    }
}

inline void check_power_two_io() {
    const string alphabet = "0123456789abcdefghijklmnopqrstuv";
    const vector<int> bases{2, 4, 8, 16, 32};
    auto check = [&](const string &s, int base) {
        BigInteger expected(s, base);
        HexBigInteger actual(s, base);
        assert(actual.to_string(10) == expected.to_string());
        assert(actual.is_zero() == expected.is_zero());
        assert(actual.is_negative() == expected.is_negative());
        for (int output_base : bases) {
            string out = actual.to_string(output_base);
            assert(out == expected.to_string(output_base));
            assert(HexBigInteger(out, output_base) == actual);
        }
    };
    for (int bits = 0; bits <= 200; ++bits) {
        BigInteger power = BigInteger(1) << bits;
        for (int delta : {-1, 0, 1}) {
            BigInteger value = power + delta;
            for (int base : bases) {
                string s = value.to_string(base);
                check(s, base);
                check("-000" + s, base);
            }
        }
    }
    mt19937 rng(228);
    for (int tc = 0; tc < 2000; ++tc) {
        int base = bases[rng() % bases.size()];
        string s(rng() % 200 + 1, '0');
        for (char &c : s) {
            c = alphabet[rng() % base];
            if (c >= 'a' && rng() % 2) c += 'A' - 'a';
        }
        s = (tc % 3 == 0 ? "-000" : tc % 3 == 1 ? "+00" : "") + s;
        check(s, base);
    }
    for (int base : bases) {
        for (string s : {"0", "-000", "+00000"}) check(s, base);
        vector<string> invalid{"", "+", "-", "--1", " 1", "1 ", "1?0", string(1, char(128))};
        invalid.push_back(string(1, "0123456789abcdefghijklmnopqrstuvwxyz"[base]));
        invalid.push_back(string(100, '1') + "?");
        for (const string &s : invalid) {
            HexBigInteger value(-42);
            assert(!value.assign(s, base));
            assert(value.is_zero() && !value.is_negative());
        }
    }
    for (int base : {-1, 0, 1, 37}) {
        HexBigInteger value(-42);
        assert(!value.assign("10", base));
        assert(value.is_zero() && !value.is_negative());
    }
}

template<class T> inline void check_text(int radix) {
    string alphabet = "0123456789abcdefghijklmnopqrstuvwxyz";
    mt19937 rng(1009 + radix);
    for (int base = 2; base <= 36; ++base) {
        for (int n : {257, 513, 1025, 4207, 16383}) {
            string s(n, '1');
            for (int i = 1; i < n; ++i) s[i] = alphabet[rng() % base];
            T x("-000" + s, base);
            assert(x.to_string(base) == "-" + s);
            assert(T(x.to_string()) == x);
            assert(T(x.to_string(35), 35) == x);
            assert(T("1" + string(n, '0'), base).to_string(base) == "1" + string(n, '0'));
        }
    }
    for (int pos = 1; pos <= 16; ++pos) for (int x = 0; x < 256; ++x) {
        string s(17, '7');
        s[pos] = char(x);
        bool ok = '0' <= x && x <= '9';
        if (radix == 16) ok |= ('A' <= x && x <= 'F') || ('a' <= x && x <= 'f');
        T v(-7);
        bool read = v.assign(s);
        assert(read == ok);
        if (ok) {
            if ('A' <= x && x <= 'F') s[pos] += 'a' - 'A';
            assert(v.to_string() == s);
        } else assert(v.is_zero() && !v.is_negative());
    }
}

int main() {
    check_power_two_io();
    check_text<BigInteger>(10);
    check_text<HexBigInteger>(16);
    check_small<BigInteger>(10);
    check_small<HexBigInteger>(16);
    check_large<BigInteger>(10);
    check_large<HexBigInteger>(16);
    check_cyclic<10>();
    check_cyclic<16>();
}
