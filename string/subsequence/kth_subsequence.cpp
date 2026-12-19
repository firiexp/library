#ifndef FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_KTH_SUBSEQUENCE_CPP
#define FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_KTH_SUBSEQUENCE_CPP

string kth_subsequence(string_view s, unsigned long long k) {
    size_t n = s.size();
    array<size_t, 256> first;
    first.fill(n);
    vector<size_t> next(n);
    vector<unsigned long long> suffix(n);
    unsigned long long total = 0;
    for (size_t i = n; i-- > 0;) {
        unsigned char c = s[i];
        next[i] = first[c];
        suffix[i] = total;
        if (total < k) {
            auto added = next[i] == n ? total + 1 : total - suffix[next[i]];
            total += min(k - total, added);
        }
        first[c] = i;
    }
    array<unsigned char, 256> rank;
    size_t sigma = 0;
    for (size_t c = 0; c < first.size(); ++c) {
        if (first[c] == n) continue;
        rank[c] = sigma;
        first[sigma++] = first[c];
    }
    string result;
    size_t pos = 0;
    while (true) {
        size_t i = n;
        for (size_t c = 0; c < sigma; ++c) {
            size_t j = first[c];
            if (j == n) continue;
            if (k <= suffix[j]) {
                i = j;
                break;
            }
            k -= suffix[j] + 1;
        }
        if (i == n) return {};
        result += s[i];
        if (k == 0) return result;
        --k;
        while (pos <= i) {
            first[rank[(unsigned char)s[pos]]] = next[pos];
            ++pos;
        }
    }
}

#endif

/**
 * @brief 辞書順で k 番目の相異なる非空部分列
 */
