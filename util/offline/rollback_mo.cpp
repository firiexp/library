#ifndef FIRIEXP_LIBRARY_UTIL_OFFLINE_ROLLBACK_MO_CPP
#define FIRIEXP_LIBRARY_UTIL_OFFLINE_ROLLBACK_MO_CPP

#include "mo.cpp"

template<class State>
inline void rollback_mo_solve(int n, const vector<MoQuery> &queries, State &state, int bucket_size = 0) {
    assert(n >= 0 && queries.size() <= numeric_limits<uint32_t>::max());
    if (queries.empty()) return;
    state.reset();
    int width = bucket_size > 0 ? bucket_size : max(1, int(n / sqrt(double(queries.size()))));
    int cutoff = width / 8;
    int longest = 0;
    vector<MoQuery> ordered;
    ordered.reserve(queries.size());
    for (const auto &q : queries) {
        assert(0 <= q.l && q.l <= q.r && q.r <= n);
        int len = q.r - q.l;
        if (!len) state.output(q.no);
        else if (len <= cutoff) {
            auto token = state.snapshot();
            for (int j = q.l; j < q.r; ++j) state.add_right(j);
            state.output(q.no);
            state.rollback(token);
        } else {
            ordered.push_back(q);
            longest = max(longest, len);
        }
    }
    if (ordered.empty()) {
        state.reset();
        return;
    }
    if (bucket_size <= 0) {
        double span = min(double(n), 2.0 * longest);
        width = max(1, int(min(double(n), 1.25 * sqrt(n * span / ordered.size()))));
    }
    if (all_of(ordered.begin(), ordered.end(), [&](const MoQuery &q) { return q.r == ordered[0].r; })) {
        width = n;
        mo_detail::sort_queries(n, ordered, width);
        reverse(ordered.begin(), ordered.end());
    } else if (size_t(n) / 2 > ordered.size()) {
        mo_detail::sort_queries(n, ordered, width);
    } else {
        vector<uint32_t> ends(size_t(n) + 1), blocks((n - 1) / width + 1);
        for (const auto &q : ordered) {
            ++ends[q.r];
            ++blocks[q.l / width];
        }
        partial_sum(ends.begin(), ends.end(), ends.begin());
        partial_sum(blocks.begin(), blocks.end(), blocks.begin());
        vector<MoQuery> tmp(ordered.size());
        for (const auto &q : ordered) tmp[--ends[q.r]] = q;
        for (size_t j = tmp.size(); j > 0;) {
            const auto &q = tmp[--j];
            ordered[--blocks[q.l / width]] = q;
        }
    }
    for (size_t begin = 0; begin < ordered.size();) {
        int pivot = ordered[begin].l;
        int boundary = pivot / width * width;
        boundary += min(width, n - boundary);
        size_t end = begin + 1;
        while (end < ordered.size() && ordered[end].l < boundary)
            pivot = max(pivot, ordered[end++].l);
        int right = pivot;
        while (begin < end) {
            int r = ordered[begin].r;
            while (right < r) state.add_right(right++);
            auto token = state.snapshot();
            int left = min(pivot, r);
            while (true) {
                const auto &q = ordered[begin++];
                while (q.l < left) state.add_left(--left);
                state.output(q.no);
                if (begin == end) break;
                const auto &next = ordered[begin];
                if (next.l > left || next.r - r > pivot - left) break;
                while (r < next.r) state.add_right(r++);
            }
            state.rollback(token);
        }
        state.reset();
    }
}

#endif

/**
 * @brief Rollbackを使うMo
 */
