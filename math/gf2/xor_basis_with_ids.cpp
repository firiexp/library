#ifndef FIRIEXP_LIBRARY_MATH_GF2_XOR_BASIS_WITH_IDS_CPP
#define FIRIEXP_LIBRARY_MATH_GF2_XOR_BASIS_WITH_IDS_CPP

template<class T>
struct XorBasisWithIds {
    static_assert(is_integral_v<T> && !is_same_v<T, bool>, "XorBasisWithIds requires integral T other than bool");
    using U = make_unsigned_t<T>;
    static constexpr int B = numeric_limits<U>::digits;
    static_assert(B <= 64, "XorBasisWithIds supports up to 64 bits");

    int size() const { return ids.size(); }
    bool empty() const { return ids.empty(); }

    bool add(T value, int id) {
        if (size() == B) return false;
        U x = static_cast<U>(value), mask = 0;
        int i = reduce(x, mask);
        if (i < 0) return false;
        if (ids.empty()) ids.reserve(8);
        basis[i] = x;
        masks[i] = mask | (U(1) << size());
        ids.push_back(id);
        return true;
    }

    optional<vector<int>> representation(T value) const {
        U x = static_cast<U>(value), mask = 0;
        if (reduce(x, mask) >= 0) return nullopt;
        int result[B], n = 0;
#if defined(__GNUC__) || defined(__clang__)
        while (mask) {
            result[n++] = ids[__builtin_ctzll(mask)];
            mask &= mask - 1;
        }
#else
        for (int i = 0; mask; ++i, mask >>= 1) if (mask & 1) result[n++] = ids[i];
#endif
        return vector<int>(result, result + n);
    }

private:
    std::array<U, B> basis{}, masks{};
    vector<int> ids;

    int reduce(U& x, U& mask) const {
        int i = B;
        while (x) {
#if defined(__GNUC__) || defined(__clang__)
            i = numeric_limits<unsigned long long>::digits - 1 - __builtin_clzll(x);
#else
            do { --i; } while (!(x >> i));
#endif
            if (!basis[i]) return i;
            x ^= basis[i];
            mask ^= masks[i];
        }
        return -1;
    }
};

#endif

/**
 * @brief 入力IDの復元付きXOR基底
 */
