#ifndef FIRIEXP_LIBRARY_STRING_PREFIX_SUBSTRING_LCS_CPP
#define FIRIEXP_LIBRARY_STRING_PREFIX_SUBSTRING_LCS_CPP

#include "../../datastructure/wavelet_matrix/wavelet_matrix.cpp"

class PrefixSubstringLCS {
    int m, n, block_size = 1;
    vector<int> gain_limit;
    vector<WaveletMatrix<int>> checkpoints;

public:
    PrefixSubstringLCS(string_view s, string_view t) : m(s.size()), n(t.size()) {
        if (m == 0 || n == 0) return;
        for (int width = n; width > 1; width /= 2) ++block_size;
        gain_limit.resize(size_t(m) * n);
        checkpoints.reserve(m / block_size);
        vector<int> top(n);
        iota(top.begin(), top.end(), 0);
        for (int i = 0; i < m; ++i) {
            int left = -1;
            for (int j = 0; j < n; ++j) {
                if (s[i] == t[j] || left > top[j]) swap(left, top[j]);
                gain_limit[size_t(i) * n + j] = left;
            }
            if ((i + 1) % block_size == 0) checkpoints.emplace_back(top);
        }
    }

    int query(int a, int b, int c) const {
        assert(0 <= a && a <= m && 0 <= b && b <= c && c <= n);
        if (a == 0 || b == c) return 0;
        int block = a / block_size;
        int length = block == 0 ? 0 : checkpoints[block - 1].count_less(b, c, b);
        for (int i = block * block_size; i < a; ++i) {
            length += b <= gain_limit[size_t(i) * n + c - 1];
        }
        return length;
    }
};

/**
 * @brief 接頭辞と部分文字列の最長共通部分列
 */

#endif
