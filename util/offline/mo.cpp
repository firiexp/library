#ifndef FIRIEXP_LIBRARY_UTIL_OFFLINE_MO_CPP
#define FIRIEXP_LIBRARY_UTIL_OFFLINE_MO_CPP

struct MoQuery {
    int l, r, no;
    MoQuery(int l, int r, int no) : l(l), r(r), no(no) {}
    MoQuery() : l(0), r(0), no(0) {}
    struct Order {
        int bucket_size;
        uint64_t key(const MoQuery &q) const {
            assert(bucket_size > 0);
            uint32_t block = q.l / bucket_size, right = q.r;
            if (!(block & 1)) right = ~right;
            return (uint64_t(block) << 32) | right;
        }
        bool operator()(const MoQuery &a, const MoQuery &b) const {
            return key(a) < key(b);
        }
    };
    bool operator<(const MoQuery &other) const {
        return Order{1}(*this, other);
    }
};

namespace mo_detail {
inline void sort_queries(int n, vector<MoQuery> &qs, int width) {
    if (qs.empty()) return;
    int lmin = n, lmax = 0, rmin = n, rmax = 0;
    for (const MoQuery &q : qs) {
        assert(0 <= q.l && q.l <= q.r && q.r <= n);
        lmin = min(lmin, q.l);
        lmax = max(lmax, q.l);
        rmin = min(rmin, q.r);
        rmax = max(rmax, q.r);
    }
    int bits = 1;
    unsigned mask = 1;
    while (mask < (unsigned)n && mask < qs.size()) {
        mask = 2 * mask + 1;
        ++bits;
    }
    vector<MoQuery> tmp;
    vector<uint32_t> count;
    assert(qs.size() <= uint32_t(-1));
    auto sort_by = [&](int lo, int hi, auto key) {
        unsigned bound = hi - lo;
        for (int shift = 0; bound; shift += bits, bound >>= bits) {
            auto digit = [&](const MoQuery &q) { return ((unsigned)(key(q) - lo) >> shift) & mask; };
            count.assign(min(bound, mask) + 1, 0);
            for (const MoQuery &q : qs) ++count[digit(q)];
            uint32_t pos = 0;
            for (auto &c : count) pos += exchange(c, pos);
            tmp.resize(qs.size());
            for (const MoQuery &q : qs) tmp[count[digit(q)]++] = q;
            qs.swap(tmp);
        }
    };
    sort_by(lmin, lmax, [](const MoQuery &q) { return q.l; });
    sort_by(rmin, rmax, [](const MoQuery &q) { return q.r; });
    sort_by(lmin / width, lmax / width, [&](const MoQuery &q) { return q.l / width; });
}

inline void order(int n, vector<MoQuery> &qs, int bucket_size) {
    if (qs.empty()) return;
    int width = bucket_size > 0 ? bucket_size : max(1, (int)(n / sqrt((double)qs.size())));
    sort_queries(n, qs, width);
    auto cost = [](const MoQuery &a, const MoQuery &b) {
        return abs(a.l - b.l) + (long long)abs(a.r - b.r);
    };
    vector<pair<size_t, int>> trace;
    MoQuery last[2];
    long long best[2] = {};
    for (size_t i = 0; i < qs.size();) {
        int block = qs[i].l / width;
        long long end = (block + 1LL) * width;
        size_t j = i + 1;
        while (j < qs.size() && qs[j].l < end) ++j;
        if (bucket_size > 0) {
            if (!(block & 1)) reverse(qs.begin() + i, qs.begin() + j);
        } else {
            long long next[2];
            int mask = 0;
            for (int k = 0; k < 2; ++k) {
                const MoQuery &first = qs[k ? j - 1 : i];
                long long a = best[0] + cost(last[0], first);
                long long b = best[1] + cost(last[1], first);
                if (b < a) mask |= 1 << k;
                next[k] = min(a, b);
            }
            trace.emplace_back(i, mask);
            for (int k = 0; k < 2; ++k) {
                best[k] = next[k];
                last[k] = qs[k ? i : j - 1];
            }
        }
        i = j;
    }
    if (bucket_size > 0) return;
    int dir = best[1] < best[0];
    size_t end = qs.size();
    while (!trace.empty()) {
        auto [i, mask] = trace.back();
        trace.pop_back();
        if (dir) reverse(qs.begin() + i, qs.begin() + end);
        dir = (mask >> dir) & 1;
        end = i;
    }
    MoQuery start;
    for (size_t i = 0; i + 2 < qs.size(); ++i) {
        const MoQuery &a = i ? qs[i - 1] : start;
        MoQuery &b = qs[i], &c = qs[i + 1];
        const MoQuery &d = qs[i + 2];
        if (cost(a, c) + cost(b, d) < cost(a, b) + cost(c, d)) swap(b, c);
    }
}
}

template<class AddLeft, class AddRight, class EraseLeft, class EraseRight, class Output>
void mo_solve(int n, const vector<MoQuery>& queries, AddLeft add_left, AddRight add_right,
              EraseLeft erase_left, EraseRight erase_right, Output output, int bucket_size = 0) {
    assert(n >= 0);
    auto qs = queries;
    mo_detail::order(n, qs, bucket_size);
    int l = 0, r = 0;
    for (const auto& q : qs) {
        while (q.l < l) add_left(--l);
        while (r < q.r) add_right(r++);
        while (l < q.l) erase_left(l++);
        while (q.r < r) erase_right(--r);
        output(q.no);
    }
}

template<class Add, class Erase, class Output>
void mo_solve(int n, const vector<MoQuery>& queries, Add add, Erase erase, Output output, int bucket_size = 0) {
    mo_solve<Add&, Add&, Erase&, Erase&, Output&>(
        n, queries, add, add, erase, erase, output, bucket_size);
}

#endif

/**
 * @brief Mo's Algorithm
 */
