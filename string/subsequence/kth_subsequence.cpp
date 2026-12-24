#ifndef FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_KTH_SUBSEQUENCE_CPP
#define FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_KTH_SUBSEQUENCE_CPP

inline string kth_subsequence(string_view s, unsigned long long k) {
    static_assert(numeric_limits<unsigned char>::digits == 8);
    static_assert(numeric_limits<size_t>::digits + numeric_limits<unsigned long long>::digits <= 128);
    using Count = unsigned __int128;
    Count rank = Count(k) + 1, total = 0;
    array<Count, 256> blocks{};
    array<Count, 16> sums{};
    int lo = 256;
    size_t start = s.size();
    while (start && total < rank) {
        size_t end = start;
        unsigned char c = s[end - 1];
        do --start; while (start && s[start - 1] == s[end - 1]);
        Count added = (end - start) * (total - blocks[c] + 1);
        lo = min(lo, int(c));
        blocks[c] += added;
        sums[c / 16] += added;
        total += added;
    }
    if (total < rank) return {};

    string result;
    if (start) {
        array<size_t, 256> minima{};
        int smallest = 256;
        for (size_t i = start; i-- > 0;) {
            unsigned char c = s[i];
            if (c == 0) {
                smallest = 0;
                minima[0] = 1 + count(s.begin(), s.begin() + i, char(0));
                break;
            }
            if (c <= smallest) {
                smallest = c;
                ++minima[c];
            }
        }
        Count before = 0;
        for (int c = min(smallest, lo); c < 256 && before < rank; ++c) {
            if (minima[c]) {
                Count step = before + 1;
                size_t take = size_t(min(Count(minima[c]), rank / step));
                result.append(take, char(c));
                rank -= take * step;
                if (!rank) return result;
            }
            before += blocks[c];
        }
    }
    for (size_t i = start; i < s.size();) {
        size_t j = i;
        unsigned char c = s[i];
        do ++j; while (j < s.size() && s[j] == s[i]);
        Count len = j - i;
        Count left = 1;
        for (int b = lo / 16; b < c / 16; ++b) left += sums[b];
        for (int b = max(lo, c / 16 * 16); b < c; ++b) left += blocks[b];
        Count step = total - blocks[c] + 1, right = step - left;
        Count take = 0;
        if (rank >= left && total - rank >= right) {
            take = 1;
            if (len > 1) {
                take = min(len, rank / left);
                if (right) take = min(take, (total - rank) / right);
            }
            result.append(size_t(take), s[i]);
            rank -= take * left;
            if (!rank) return result;
        }
        if (rank >= left) rank -= (len - take) * step;
        Count removed = len * step;
        blocks[c] -= removed;
        sums[c / 16] -= removed;
        total -= removed;
        i = j;
    }
    return {};
}

#endif

/**
 * @brief 辞書順で k 番目の相異なる非空部分列
 */
