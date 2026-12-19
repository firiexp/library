#ifndef FIRIEXP_LIBRARY_STRING_PALINDROME_LONGEST_PALINDROME_QUERY_CPP
#define FIRIEXP_LIBRARY_STRING_PALINDROME_LONGEST_PALINDROME_QUERY_CPP

#include "manacher.cpp"
#include "../../datastructure/static_range/sparsetable.cpp"

class LongestPalindromeQuery {
    struct Maximum {
        using T = int;
        static int f(int a, int b) { return max(a, b); }
    };
    SparseTable<Maximum> odd, even;

public:
    explicit LongestPalindromeQuery(const string &s) {
        PalindromeRadii radii(s);
        odd.build(radii.odd);
        even.build(radii.even);
    }

    int query(int l, int r) const {
        if (l == r) return 0;
        auto radius = [&](const SparseTable<Maximum> &table, int parity) {
            int low = 0, high = (r - l + parity) / 2;
            while (low < high) {
                int h = low + (high - low + 1) / 2;
                if (table.query(l + h - parity, r - h + 1) >= h) low = h;
                else high = h - 1;
            }
            return low;
        };
        int a = radius(odd, 1), b = radius(even, 0);
        return max(2 * a - 1, 2 * b);
    }
};

#endif

/**
 * @brief 区間内の最長回文の長さ
 */
