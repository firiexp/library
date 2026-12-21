#ifndef FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_BOUNDED_EDIT_DISTANCE_CPP
#define FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_BOUNDED_EDIT_DISTANCE_CPP

#include "edit_distance.cpp"
#include "../suffix/suffix_array_query.cpp"

inline int bounded_edit_distance(std::string_view a, std::string_view b, int k) {
    if (a.size() > b.size()) std::swap(a, b);
    assert(k >= 0 && b.size() <= std::numeric_limits<int>::max());
    using Index = long long;
    const Index n = a.size(), m = b.size(), diff = m - n;
    if (diff > k) return -1;
    constexpr Index word_bits = 64;
    if ((n * m + word_bits - 1) / word_bits <= Index(k) * k) {
        int d = edit_distance(a, b);
        return d <= k ? d : -1;
    }

    const Index offset = (k - diff) / 2 + 1, target = offset + diff;
    const Index width = offset + target - 1;
    constexpr Index cache_line = 64;
    const Index max_block = (std::numeric_limits<int>::max() - width) / 2;
    const Index block = std::min(cache_line * width, max_block);

    struct Diagonal {
        Index reach[2];
        int next;
    };
    std::vector<Diagonal> diag(width + 2);
    std::vector<int> head(Index(k) + 1, -1), active;
    auto schedule = [&](int t, Index e) {
        diag[t].next = head[e];
        head[e] = t;
    };
    for (int t = 1; t <= width; ++t) schedule(t, std::abs(t - offset));
    active.reserve(width);

    for (Index start = 0; start < n; start += block) {
        Index stop = std::min(n, start + block);
        Index l = std::max<Index>(0, start - offset + 1);
        Index r = std::min(m, stop + width - offset);
        Index remaining = (stop - start) + (r - l);
        std::optional<SuffixArrayQuery> sa;
        auto extend = [&](Index x, Index d) {
            Index end = std::min(stop, m - d);
            if (x >= end || a[x] != b[x + d]) return x;
            if (remaining <= 0) {
                if (!sa) {
                    std::string text(a.substr(start, stop - start));
                    sa.emplace(text.append(b.substr(l, r - l)));
                }
                return x + std::min<Index>(end - x, sa->lce(x - start, stop - start + x + d - l));
            }
            constexpr Index bytes = sizeof(unsigned long long);
            Index begin = x;
            while (end - x >= bytes && std::memcmp(a.data() + x, b.data() + x + d, bytes) == 0) {
                x += bytes;
            }
            while (x < end && a[x] == b[x + d]) ++x;
            remaining -= (x - begin) / cache_line;
            return x;
        };

        for (auto &d : diag) d.reach[0] = d.reach[1] = start - 1;
        active.clear();
        bool reached = false;
        for (int e = 0; e <= k; ++e) {
            for (int t = head[e]; t != -1; t = diag[t].next) active.push_back(t);
            head[e] = -1;
            int p = e & 1, count = 0;
            for (int t : active) {
                if (std::abs(t - target) > k - e) continue;
                Index x = std::max(diag[t].reach[p], diag[t + 1].reach[p]) + 1;
                x = extend(std::max(x, diag[t - 1].reach[p]), t - offset);
                diag[t].reach[p ^ 1] = std::min(stop, x);
                if (x >= stop) {
                    if (stop == n && t == target) return e;
                    reached = true;
                    schedule(t, e);
                } else active[count++] = t;
            }
            active.resize(count);
        }
        if (!reached) return -1;
    }
    return -1;
}

#endif

/**
 * @brief 回数上限付き編集距離
 */
