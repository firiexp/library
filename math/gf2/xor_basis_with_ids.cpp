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
        U x = static_cast<U>(value), mask = 0;
        while (x != 0) {
            int i = 63 - __builtin_clzll(x);
            if (basis[i] != 0) {
                x ^= basis[i];
                mask ^= masks[i];
            } else {
                basis[i] = x;
                masks[i] = mask ^ (U(1) << ids.size());
                ids.push_back(id);
                return true;
            }
        }
        return false;
    }

    optional<vector<int>> representation(T value) const {
        U x = static_cast<U>(value), mask = 0;
        while (x != 0) {
            int i = 63 - __builtin_clzll(x);
            if (basis[i] == 0) return nullopt;
            x ^= basis[i];
            mask ^= masks[i];
        }
        vector<int> result;
        while (mask != 0) {
            result.push_back(ids[__builtin_ctzll(mask)]);
            mask &= mask - 1;
        }
        return result;
    }

private:
    std::array<U, B> basis{}, masks{};
    vector<int> ids;
};

#endif

/**
 * @brief 入力IDの復元付きXOR基底
 */
