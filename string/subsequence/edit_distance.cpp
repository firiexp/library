#ifndef FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_EDIT_DISTANCE_CPP
#define FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_EDIT_DISTANCE_CPP

inline int edit_distance(std::string_view a, std::string_view b) {
    if (a.size() > b.size()) std::swap(a, b);
    assert(b.size() <= std::numeric_limits<int>::max());
    while (!a.empty() && a.front() == b.front()) {
        a.remove_prefix(1);
        b.remove_prefix(1);
    }
    while (!a.empty() && a.back() == b.back()) {
        a.remove_suffix(1);
        b.remove_suffix(1);
    }
    if (a.empty()) return int(b.size());
    if (a.size() == 1) return int(b.size()) - int(b.find(a.front()) != std::string_view::npos);

    using Word = unsigned long long;
    std::vector<signed char> delta;
    if (a.size() > 64) {
        std::swap(a, b);
        delta.assign(b.size(), 1);
    }
    int distance = int(a.size());
    while (!a.empty()) {
        int len = std::min<std::size_t>(64, a.size());
        Word mask[256];
        if (b.size() < 16) {
            for (unsigned char c : a) mask[c] = 0;
            for (unsigned char c : b) mask[c] = 0;
        } else {
            std::fill(mask, mask + 256, 0);
        }
        for (int i = 0; i < len; ++i) mask[(unsigned char)a[i]] |= 1ULL << i;
        a.remove_prefix(len);
        Word positive = ~0ULL, negative = 0;
        for (std::size_t j = 0; j < b.size(); ++j) {
            int in = delta.empty() ? 1 : delta[j];
            Word equal = mask[(unsigned char)b[j]];
            Word vertical = equal | negative;
            equal |= Word(in < 0);
            Word horizontal = (((equal & positive) + positive) ^ positive) | equal;
            Word plus = negative | ~(horizontal | positive);
            Word minus = positive & horizontal;
            int out = int(plus >> (len - 1) & 1) - int(minus >> (len - 1) & 1);
            plus = (plus << 1) | Word(in > 0);
            minus = (minus << 1) | Word(in < 0);
            positive = minus | ~(vertical | plus);
            negative = plus & vertical;
            if (a.empty()) distance += out;
            else delta[j] = out;
        }
    }
    return distance;
}

#endif

/**
 * @brief 編集距離(ビット並列)
 */
