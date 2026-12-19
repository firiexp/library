#ifndef FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_PREFIX_SUBSTRING_LCS_CPP
#define FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_PREFIX_SUBSTRING_LCS_CPP

#include "../../datastructure/wavelet_matrix/wavelet_matrix.cpp"

class PrefixSubstringLCS {
    using Word = unsigned long long;
    static constexpr int width = 48;
    static constexpr int table_limit = 1024;
    static constexpr int packed_limit = 32767;
    static constexpr int step = 32;
    int m, n, block_size = 1, last_partial, stride = 0, groups = 0;
    vector<Word> packed;
    vector<int> gain_limit;
    vector<Word> table;
    vector<WaveletMatrix<int>> checkpoints;

    static int offset(int chunk) {
        return width * chunk * (chunk + 1) / 2;
    }

    static int count_gains(const Word* gains, int length, int b) {
        constexpr Word unit = 0x0001000100010001ULL;
        Word bias = unit * (packed_limit - b);
        int last = (length - 1) / 4;
        Word mask = ~Word(0) >> (16 * (3 - (length - 1) % 4));
        Word sum = ((gains[last] + bias) >> 15) & unit & mask;
        for (int i = 0; i < last; ++i) sum += ((gains[i] + bias) >> 15) & unit;
        return (sum * unit) >> 48;
    }

    void append_checkpoint(const vector<int>& top) {
        vector<int> count(n);
        vector<Word> add(n + 1);
        for (int j = 0; j < n; j += width) {
            int end = min(n, j + width);
            fill(add.begin(), add.begin() + end, 0);
            fill(count.begin() + j, count.begin() + end, j);
            for (int k = j; k < end; ++k) add[top[k]] |= Word(1) << (k - j);
            Word bits = 0;
            for (int b = 0; b < end; ++b) {
                bits |= add[b];
                table.push_back((Word(count[b]) << width) | bits);
                count[b] += wavelet_matrix_detail::popcount(bits);
            }
        }
    }

    int query_blocks(int a, int b, int c) const {
        int block, length = 0;
        if (n <= packed_limit) {
            block = a / step;
            int rem = a % step;
            if (rem) {
                const Word* p = packed.data() + (size_t(block) * n + c - 1) * groups;
                length = count_gains(p, rem, b);
            }
        } else {
            block = a / block_size;
            for (int i = block * block_size; i < a; ++i) length += b < gain_limit[size_t(i) * n + c - 1];
        }
        if (!block) return length;
        if (n > table_limit) return length + checkpoints[block - 1].count_less_index(b, c, b + 1);
        int chunk = (c - 1) / width;
        Word bits = table[size_t(block - 1) * stride + offset(chunk) + b];
        Word tail = bits << (63 - (c - 1) % width);
        return length + int(bits >> width) + wavelet_matrix_detail::popcount(tail) - b;
    }

public:
    PrefixSubstringLCS(string_view s, string_view t) : m(s.size()), n(t.size()), last_partial(m) {
        if (m == 0 || n == 0) return;
        vector<int> top(n), ranks;
        iota(top.begin(), top.end(), 1);
        if (n <= packed_limit) {
            block_size = step;
            groups = (min(m, step) + 3) / 4;
            packed.resize(size_t((m - 1) / step + 1) * n * groups);
        } else {
            for (int k = n; k > 1; k /= 2) ++block_size;
            gain_limit.resize(size_t(m) * n);
        }
        if (m >= block_size && n <= table_limit) {
            stride = n + offset((n - 1) / width);
            table.reserve(size_t(m / block_size) * stride);
        } else if (m >= block_size) {
            checkpoints.reserve(m / block_size);
            ranks.resize(n + 1);
            iota(ranks.begin(), ranks.end(), 0);
        }
        int matched = 0;
        for (int i = 0; i < m; ++i) {
            if (s[i] == t[matched]) ++matched;
            if (matched == n) {
                last_partial = i;
                break;
            }
            int left = 0;
            size_t pos = size_t(i / step) * n * groups + (i % step) / 4;
            for (int j = 0; j < n; ++j, pos += groups) {
                if (s[i] == t[j] || left > top[j]) swap(left, top[j]);
                if (n <= packed_limit) packed[pos] |= Word(left) << (16 * (i % 4));
                else gain_limit[size_t(i) * n + j] = left;
            }
            if ((i + 1) % block_size == 0) {
                if (n <= table_limit) append_checkpoint(top);
                else checkpoints.emplace_back().build_from_index(top, ranks);
            }
        }
    }

    int query(int a, int b, int c) const {
        assert(0 <= a && a <= m && 0 <= b && b <= c && c <= n);
        if (a == 0 || b == c) return 0;
        if (a > last_partial) return c - b;
        if (a == 1) {
            int x = n <= packed_limit ? int(packed[(c - 1) * groups] & 65535) : gain_limit[c - 1];
            return b < x;
        }
        return query_blocks(a, b, c);
    }
};

/**
 * @brief 接頭辞と部分文字列の最長共通部分列
 */

#endif
