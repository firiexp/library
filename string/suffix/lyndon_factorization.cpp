#ifndef FIRIEXP_LIBRARY_STRING_SUFFIX_LYNDON_FACTORIZATION_CPP
#define FIRIEXP_LIBRARY_STRING_SUFFIX_LYNDON_FACTORIZATION_CPP

inline vector<pair<int, int>> lyndon_factorization(const string &s) {
    int n = (int)s.size();
    vector<pair<int, int>> res;
    for (int i = 0; i < n;) {
        int j = i + 1, k = i;
        while (j < n && (unsigned char)s[k] <= (unsigned char)s[j]) {
            if ((unsigned char)s[k] < (unsigned char)s[j]) k = i;
            else ++k;
            ++j;
        }
        int len = j - k;
        while (i <= k) {
            res.emplace_back(i, i + len);
            i += len;
        }
    }
    return res;
}

#endif

/**
 * @brief Lyndon分解(Lyndon Factorization)
 */
