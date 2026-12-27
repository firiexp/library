#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;
inline constexpr ull M = (1ULL << 61) - 1;
enum { MASK30, MASK31, rd };
#include "../util/basic/fastio.cpp"
#include "../string/rolling_hash/rolling_hash.cpp"
#include "../string/rolling_hash/rolling_hash_ull.cpp"
#include "../string/rolling_hash/rolling_hash_ull.cpp"
#include "../string/rolling_hash/rolling_hash.cpp"
#include "../string/suffix/lyndon_factorization.cpp"

inline constexpr int MOD = 1000000007;

inline void hash_check(const string &s) {
    const RollingHash<MOD> small(s);
    const RollingHashUll large(s);
    for (int l = 0; l <= int(s.size()); ++l) {
        ull expected_small = 0, expected_large = 0;
        for (int r = l; r <= int(s.size()); ++r) {
            if (r > l) {
                unsigned char byte = s[r - 1];
                expected_small = (expected_small * 127 + byte) % MOD;
                expected_large = ((__uint128_t)expected_large * 127 + byte) % M;
            }
            const string sub = s.substr(l, r - l);
            RollingHash<MOD> small_sub(sub);
            RollingHashUll large_sub(sub);
            assert(small.get(l, r) == ll(expected_small));
            assert(small_sub.get(0, sub.size()) == ll(expected_small));
            assert(large.get(l, r) == expected_large);
            assert(large_sub.get(0, sub.size()) == expected_large);
            assert(RollingHashUll::val(sub) == expected_large);
        }
    }
}

inline void lyndon_check(const string &s) {
    auto factors = lyndon_factorization(s);
    int end = 0;
    string previous;
    for (auto [l, r] : factors) {
        assert(l == end && l < r && r <= int(s.size()));
        string word = s.substr(l, r - l);
        for (int i = 1; i < int(word.size()); ++i) assert(word < word.substr(i));
        if (l > 0) assert(previous >= word);
        previous = word;
        end = r;
    }
    assert(end == int(s.size()));
}

template<class Hash>
inline void shared_powers_check() {
    string s(64, 'a');
    const Hash original(s);
    const auto expected = Hash::val(s);
    size_t size = Hash::p().size();
    for (int n : {0, 1, 0, 32}) {
        Hash::reserve_powers(n);
        assert(Hash::p().size() == size);
        assert(original.get(0, s.size()) == expected);
        assert(original.get(1, 2) == 'a');
    }
    Hash::reserve_powers(size + 200);
    assert(Hash::p().size() > size + 200);
    bool too_large = false;
    try {
        Hash::reserve_powers(numeric_limits<size_t>::max());
    } catch (const length_error&) {
        too_large = true;
    }
    assert(too_large);
    assert(original.get(0, s.size()) == expected);
}

inline void standalone_hash_check() {
    mt19937 rng(179);
    for (int n : {0, 1, 255, 1024}) {
        string s(n, '\0');
        ull expected = 0;
        for (char &c : s) {
            c = char(rng() % 256);
            expected = ((__uint128_t)expected * RollingHashUll::B() + (unsigned char)c) % M;
        }
        for (int prepared : {1, n + 20}) {
            RollingHashUll::p() = {1, RollingHashUll::B()};
            RollingHashUll::reserve_powers(prepared);
            const auto powers = RollingHashUll::p();
            const auto capacity = RollingHashUll::p().capacity();
            assert(RollingHashUll::val(s) == expected);
            assert(RollingHashUll::p() == powers);
            assert(RollingHashUll::p().capacity() == capacity);
            RollingHashUll rh(s);
            assert(rh.get(0, n) == expected);
            RollingHashUll::reserve_powers(n + 100);
            assert(RollingHashUll::p().size() >= size_t(n + 101));
            assert(rh.get(0, n) == expected);
        }
    }
}

inline void large_base_hash_check() {
    mt19937_64 rng(224);
    for (ull base : {2ULL, 911382323ULL, M / 2, M - 2, M - 1}) {
        RollingHashUll::B() = base;
        RollingHashUll::p() = {1, base};
        for (int tc = 0; tc < 100; ++tc) {
            string s(tc, '\0');
            for (char &c : s) c = char(rng() % 256);
            RollingHashUll rh(s);
            for (int l = 0; l <= int(s.size()); ++l) {
                ull expected = 0;
                for (int r = l; r <= int(s.size()); ++r) {
                    if (r > l) expected = ((__uint128_t)expected * base + (unsigned char)s[r - 1]) % M;
                    assert(rh.get(l, r) == expected);
                }
            }
            assert(RollingHashUll::val(s) == rh.get(0, s.size()));
        }
    }
    RollingHashUll::B() = 127;
    RollingHashUll::p() = {1, 127};
}

template<class Hash, class T>
inline void check_symbols(const vector<T>& input, const vector<__int128_t>& symbols, ull mod) {
    const Hash hash(input);
    int n = input.size();
    assert(symbols.size() == input.size());
    const typename Hash::Repeat repeat(64), empty(0);
    for (int i = 0; i < n; ++i) {
        T x = input[i];
        assert(empty.get(x, 0) == 0);
        __int128_t expected = 0;
        for (int len = 0; len <= 64; ++len) {
            assert(repeat.get(x, len) == expected);
            expected = (expected * Hash::B() + symbols[i]) % mod;
            if (expected < 0) expected += mod;
        }
        assert(repeat.get(x, 64) == Hash::val(vector<T>(64, x)));
    }
    for (int l = 0; l <= n; ++l) {
        __int128_t expected = 0;
        for (int r = l; r <= n; ++r) {
            if (r > l) {
                expected = (expected * Hash::B() + symbols[r - 1]) % mod;
                if (expected < 0) expected += mod;
            }
            assert(hash.get(l, r) == expected);
        }
    }
    assert(Hash::val(input) == hash.get(0, n));
}

template<class Hash>
inline void check_ranges(const string& a, const string& b) {
    const string padded = "(" + b + ")";
    const string_view view(padded.data() + 1, b.size());
    const Hash first(a), second(view);
    assert(Hash::val(view) == second.get(0, b.size()));
    for (int l = 0; l <= int(a.size()); ++l) {
        for (int r = l; r <= int(a.size()); ++r) {
            for (int i = 0; i <= int(b.size()); ++i) {
                for (int j = i; j <= int(b.size()); ++j) {
                    int length = 0;
                    while (l + length < r && i + length < j && a[l + length] == b[i + length]) ++length;
                    assert(first.lcp(l, r, second, i, j) == length);
                    auto joined = Hash::concat(first.get(l, r), second.get(i, j), j - i);
                    assert(joined == Hash::val(a.substr(l, r - l) + b.substr(i, j - i)));
                }
            }
        }
    }
}

template<class Hash>
inline void api_check(ull mod) {
    static_assert(is_default_constructible_v<Hash>);
    static_assert(!is_constructible_v<Hash, int> && !is_constructible_v<Hash, size_t>);
    static_assert(is_constructible_v<Hash, string_view> && !is_convertible_v<string_view, Hash>);
    static_assert(is_constructible_v<Hash, const string&> && !is_convertible_v<const string&, Hash>);
    static_assert(is_constructible_v<Hash, const char*> && !is_convertible_v<const char*, Hash>);
    static_assert(is_constructible_v<Hash, vector<int>> && !is_convertible_v<vector<int>, Hash>);
    const Hash empty;
    const Hash literal("abc");
    assert(empty.get(0, 0) == 0 && empty.lcp(0, 0, empty, 0, 0) == 0);
    assert(literal.lcp(0, 3, empty, 0, 0) == 0 && empty.lcp(0, 0, literal, 0, 3) == 0);
    assert(literal.get(0, 3) == Hash::val("abc"));
    const vector<int> numbers = {-1, 0, 1, -1};
    const vector<ull> residues = {mod - 1, 0, 1};
    const Hash integer_hash(numbers), residue_hash(residues);
    assert(integer_hash.lcp(0, 4, residue_hash, 0, 3) == 3);
    assert(Hash::val(numbers) == Hash::concat(Hash::val(residues), Hash::val(vector<int>{-1}), 1));

    check_symbols<Hash>(vector<char>{char(255), 0, char(128)}, {255, 0, 128}, mod);
    check_symbols<Hash>(vector<signed char>{-1, -128, 0, 1}, {255, 128, 0, 1}, mod);
    check_symbols<Hash>(vector<unsigned char>{0, 128, 255}, {0, 128, 255}, mod);
    check_symbols<Hash>(vector<bool>{true, false, true}, {1, 0, 1}, mod);
    check_symbols<Hash>(vector<short>{SHRT_MIN, -1, SHRT_MAX}, {SHRT_MIN, -1, SHRT_MAX}, mod);
    check_symbols<Hash>(vector<unsigned short>{0, USHRT_MAX}, {0, USHRT_MAX}, mod);
    check_symbols<Hash>(vector<int>{INT_MIN, INT_MAX}, {INT_MIN, INT_MAX}, mod);
    check_symbols<Hash>(vector<unsigned>{0, UINT_MAX}, {0, UINT_MAX}, mod);
    check_symbols<Hash>(vector<ll>{LLONG_MIN, -1, ll(mod), LLONG_MAX}, {LLONG_MIN, -1, mod, LLONG_MAX}, mod);
    check_symbols<Hash>(vector<ull>{ULLONG_MAX, mod + 1, 0}, {ULLONG_MAX, mod + 1, 0}, mod);
    check_symbols<Hash>(vector<int>{}, {}, mod);

    const typename Hash::Repeat repeat(65537);
    for (int len : {0, 1, 256, 65535, 65536, 65537}) {
        for (char c : {'a', '\0', char(255)}) {
            assert(repeat.get(c, len) == Hash::val(string(len, c)));
        }
    }

    const string tail(500, 'z');
    Hash::p() = {1, Hash::B()};
    auto h = Hash::concat(Hash::val("x"), Hash::val(tail), tail.size());
    assert(h == Hash::val("x" + tail));
    assert(Hash::p().size() > tail.size());

    check_ranges<Hash>("banana", "ananas");
    check_ranges<Hash>("", "");
    check_ranges<Hash>(string("a\0\xff", 3), string("\0\xff!", 3));
    mt19937 rng(516);
    for (int t = 0; t < 80; ++t) {
        string a(rng() % 9, 'a'), b(rng() % 9, 'a');
        for (char& c : a) c += rng() % 3;
        for (char& c : b) c += rng() % 3;
        check_ranges<Hash>(a, b);
    }
}

template<class Hash>
inline void check_hash_tables(ull mod) {
    using Value = typename Hash::Value;
    mt19937_64 rng(529);
    for (ull base : {1ULL, 2ULL, mod / 2, mod - 2, mod - 1}) {
        Hash::B() = base;
        Hash::p() = {1, Value(base)};
        for (int n : {0, 1, 2, 3, 4, 5, 6, 8, 9, 17, 34, 39, 40, 257, 1024, 1025}) {
            Hash::reserve_powers(n);
            vector<ull> v(n);
            for (int i = 0; i < n; ++i) v[i] = i % 3 == 0 ? mod - 1 : i % 3 == 1 ? ULLONG_MAX : rng();
            const Hash h(v);
            typename Hash::Repeat repeat(n);
            __uint128_t power = 1, sum = 0, prefix = 0;
            for (int i = 0; i <= n; ++i) {
                assert(Hash::p()[i] == Value(power));
                assert(h.get(0, i) == Value(prefix));
                assert(repeat.get(mod - 1, i) == Value(sum));
                assert(Hash::concat(h.get(0, i), h.get(i, n), n - i) == h.get(0, n));
                if (i == n) break;
                power = power * base % mod;
                prefix = (prefix * base + v[i]) % mod;
                sum = (sum * base + mod - 1) % mod;
            }
            assert(Hash::val(v) == Value(prefix));
        }
    }
}

int main() {
    using Other = RollingHash<1000000009>;
    {
        const Other other("abc");
        const RollingHashUll first("abc"), second("zabc");
        assert(other.lcp(0, 3, Other("zabc"), 1, 4) == 3);
        assert(first.lcp(0, 3, second, 1, 4) == 3);
    }
    RollingHash<MOD>::B() = 911382323;
    RollingHashUll::B() = 911382323;
    RollingHashUll::p() = {1, 911382323};
    api_check<RollingHash<MOD>>(MOD);
    api_check<RollingHashUll>(M);
    check_symbols<RollingHash<3>>(vector<unsigned char>{255, 254, 128}, {255, 254, 128}, 3);
    RollingHash<INT_MAX>::B() = INT_MAX - 1;
    check_symbols<RollingHash<INT_MAX>>(vector<ull>{ULLONG_MAX, 0, INT_MAX - 1},
                                         {ULLONG_MAX, 0, INT_MAX - 1}, INT_MAX);
    RollingHashUll::B() = M - 1;
    RollingHashUll::p() = {1, M - 1};
    check_symbols<RollingHashUll>(vector<ull>{M - 1, M - 2, ULLONG_MAX}, {M - 1, M - 2, ULLONG_MAX}, M);
    RollingHash<MOD>::B() = 127;
    RollingHash<MOD>::p() = {1, 127};
    RollingHashUll::B() = 127;
    assert(RollingHashUll::val("ab") == 'a' * 127 + 'b');
    large_base_hash_check();
    standalone_hash_check();
    shared_powers_check<RollingHash<MOD>>();
    shared_powers_check<RollingHashUll>();
    hash_check("abc");
    hash_check(string(80, '\0'));
    hash_check(string{char(255), char(127), 1, 1, 1, 1, 1});
    string subtraction_case;
    for (int byte : {52, 238, 54, 138, 29, 92, 151, 22, 86, 21, 6, 9, 155, 217, 111, 94,
                    133, 220, 239, 101, 237, 127, 15, 83, 108, 190, 213, 198, 175, 154, 9, 95})
        subtraction_case += char(byte);
    hash_check(subtraction_case);
    const unsigned char alphabet[] = {0, 127, 128, 255};
    for (int n = 0, count = 1; n <= 6; ++n, count *= 4) {
        for (int mask = 0; mask < count; ++mask) {
            string s(n, '\0');
            int digits = mask;
            for (char &c : s) {
                c = char(alphabet[digits % 4]);
                digits /= 4;
            }
            lyndon_check(s);
            if (n <= 5) hash_check(s);
        }
    }
    for (int n : {15, 16, 17, 18, 31, 32, 33, 47, 48, 49, 63, 64, 65, 127, 128, 129, 257}) {
        for (int k : {1, 2, 3, 7, 15, 16, 17, 31, 32, 33}) {
            string s(n, char(255));
            for (int i = 0; i < n; i += k) s[i] = char(128);
            lyndon_check(s);
            s.back() = 0;
            lyndon_check(s);
            s.back() = char(255);
            lyndon_check(s);
        }
    }
    for (int run : {2, 3, 4, 7, 8, 15, 16, 17}) {
        for (int gap = 0; gap < 32; ++gap) {
            for (int len : {run - 1, run, run + 1}) {
                string s(run, char(128));
                s += string(gap + 1, char(255)) + string(len, char(128));
                lyndon_check(s + char(255));
                lyndon_check(s + char(127) + string(17, char(128)));
            }
        }
    }
    mt19937 rng(57);
    for (int tc = 0; tc < 100; ++tc) {
        string s(rng() % 40, '\0');
        for (char &c : s) c = char(rng() % 256);
        hash_check(s);
        lyndon_check(s);
    }
    check_hash_tables<RollingHashUll>(M);
    check_hash_tables<RollingHash<MOD>>(MOD);
    check_hash_tables<RollingHash<3>>(3);
}
