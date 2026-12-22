#ifndef FIRIEXP_LIBRARY_STRING_ROLLING_HASH_ROLLING_HASH_COMMON_CPP
#define FIRIEXP_LIBRARY_STRING_ROLLING_HASH_ROLLING_HASH_COMMON_CPP

namespace rolling_hash_detail {

template<class Arithmetic, class T>
long long symbol(T x) {
    static_assert(is_integral_v<T> && sizeof(T) <= 8);
    if constexpr (is_same_v<T, char> || is_same_v<T, signed char> || is_same_v<T, unsigned char>) {
        return static_cast<unsigned char>(x);
    } else if constexpr (is_signed_v<T>) {
        constexpr long long Mod = Arithmetic::mod;
        long long r = static_cast<long long>(x) % Mod;
        return r < 0 ? r + Mod : r;
    } else {
        return Arithmetic::reduce(x);
    }
}

template<class Arithmetic>
struct BasicRollingHash {
    using Value = typename Arithmetic::Value;
    vector<Value> hash;

    static Value& B() {
        static Value base = Arithmetic::base();
        return base;
    }

    static vector<Value>& p() {
        static vector<Value> powers{1, B()};
        return powers;
    }

    BasicRollingHash() : hash(1, 0) {}

    template<class S, enable_if_t<is_convertible_v<const S&, string_view>, int> = 0>
    explicit BasicRollingHash(const S& s) { build(string_view(s)); }

    template<class T>
    explicit BasicRollingHash(const vector<T>& s) { build(s); }

    Value get(int l, int r) const {
        assert(0 <= l && l <= r && size_t(r) < hash.size());
        return Arithmetic::subtract(hash[r], hash[l], p()[r - l]);
    }

    static Value val(string_view s) { return fold<false>(s, nullptr); }

    template<class T>
    static Value val(const vector<T>& s) { return fold<false>(s, nullptr); }

    class Repeat {
        vector<Value> unit;

    public:
        explicit Repeat(int n) {
            assert(n >= 0);
            unit.resize(size_t(n) + 1);
            Value base = B();
            for (int i = 0; i < n; ++i) unit[i + 1] = Arithmetic::append(unit[i], base, 1);
        }

        template<class T>
        Value get(T x, int len) const {
            assert(0 <= len && size_t(len) < unit.size());
            return Arithmetic::append(unit[len], symbol<Arithmetic>(x), 0);
        }
    };

    static Value concat(Value h1, Value h2, int len2) {
        assert(len2 >= 0);
        reserve_powers(len2);
        return Arithmetic::append(h1, p()[len2], h2);
    }

    int lcp(int l1, int r1, const BasicRollingHash& other, int l2, int r2) const {
        assert(0 <= l1 && l1 <= r1 && size_t(r1) < hash.size());
        assert(0 <= l2 && l2 <= r2 && size_t(r2) < other.hash.size());
        int low = 0, high = min(r1 - l1, r2 - l2);
        while (low < high) {
            int mid = high - (high - low) / 2;
            if (get(l1, l1 + mid) == other.get(l2, l2 + mid)) low = mid;
            else high = mid - 1;
        }
        return low;
    }

    static void reserve_powers(size_t n) {
        auto& powers = p();
        size_t first = powers.size();
        if (first > n) return;
        Value base = B();
        powers.insert(powers.end(), n - first + 1, 0);
        for (size_t i = first; i <= n; ++i) powers[i] = Arithmetic::append(powers[i - 1], base, 0);
    }

private:
    template<bool Store, class Sequence>
    static Value fold(const Sequence& s, Value* prefix) {
        Value h = 0, base = B();
        for (size_t i = 0; i < s.size(); ++i) {
            h = Arithmetic::append(h, base, symbol<Arithmetic>(s[i]));
            if constexpr (Store) prefix[i + 1] = h;
        }
        return h;
    }

    template<class Sequence>
    void build(const Sequence& s) {
        reserve_powers(s.size());
        hash.resize(s.size() + 1);
        fold<true>(s, hash.data());
    }
};

}

#endif

/**
 * @brief ローリングハッシュの共通処理
 */
