#ifndef FIRIEXP_LIBRARY_UTIL_OFFLINE_MO_WITH_UPDATES_CPP
#define FIRIEXP_LIBRARY_UTIL_OFFLINE_MO_WITH_UPDATES_CPP

struct MoUpdateQuery {
    int l, r, t, no;
    MoUpdateQuery(int l, int r, int t, int no) : l(l), r(r), t(t), no(no) {}
    MoUpdateQuery() : MoUpdateQuery(0, 0, 0, 0) {}
};

namespace mo_update_detail {
inline vector<MoUpdateQuery> order(int n, const vector<MoUpdateQuery> &queries, int bucket_size) {
    if (queries.empty()) return {};
    if (bucket_size > 0) {
        vector<pair<array<int, 3>, size_t>> keys;
        keys.reserve(queries.size());
        for (size_t i = 0; i < queries.size(); ++i) {
            const auto &q = queries[i];
            int left_block = q.l / bucket_size, right_block = q.r / bucket_size;
            int right_order = (left_block & 1) ? right_block : -right_block;
            int time_order = ((left_block ^ right_block) & 1) ? -q.t : q.t;
            keys.push_back({{left_block, right_order, time_order}, i});
        }
        sort(keys.begin(), keys.end());
        vector<MoUpdateQuery> qs;
        qs.reserve(keys.size());
        for (const auto &entry : keys) qs.push_back(queries[entry.second]);
        return qs;
    }
    auto qs = queries;
    auto distance = [](const MoUpdateQuery &a, const MoUpdateQuery &b) {
        return abs(a.l - b.l) + (long long)abs(a.r - b.r) + abs(a.t - b.t);
    };
    vector<MoUpdateQuery> tmp(qs.size());
    int tmax = 0;
    for (const auto &q : qs) tmax = max(tmax, q.t);
    double weight = clamp(sqrt(double(n) / max(1, tmax)), 1.0, 3.0);
    auto build = [&](auto &&self, MoUpdateQuery *first, MoUpdateQuery *last) -> void {
        if (last - first <= 2) return;
        auto lo = *first, hi = lo;
        for (auto p = first + 1; p != last; ++p) {
            lo.l = min(lo.l, p->l);
            lo.r = min(lo.r, p->r);
            lo.t = min(lo.t, p->t);
            hi.l = max(hi.l, p->l);
            hi.r = max(hi.r, p->r);
            hi.t = max(hi.t, p->t);
        }
        int x = hi.l - lo.l, y = hi.r - lo.r, z = hi.t - lo.t;
        if (!x && !y && !z) return;
        auto split = [&](auto key) {
            int mid = lo.*key + (hi.*key - lo.*key) / 2;
            size_t left = 0, right = last - first;
            for (auto p = first; p != last; ++p) {
                bool lower = p->*key <= mid;
                tmp[lower ? left : right - 1] = *p;
                left += lower;
                right -= !lower;
            }
            return left;
        };
        size_t left = weight * z > (x + double(y)) / 2 ? split(&MoUpdateQuery::t)
                    : x >= y ? split(&MoUpdateQuery::l) : split(&MoUpdateQuery::r);
        copy(tmp.begin(), tmp.begin() + (last - first), first);
        auto cut = first + left;
        self(self, first, cut);
        self(self, cut, last);
        auto &a = *first, &b = cut[-1], &c = *cut, &d = last[-1];
        long long ac = distance(a, c), ad = distance(a, d);
        long long bc = distance(b, c), bd = distance(b, d);
        bool flip = min(ac, ad) < min(bc, bd);
        if (flip) reverse(first, cut);
        if (flip ? ad < ac : bd < bc) reverse(cut, last);
    };
    build(build, qs.data(), qs.data() + qs.size());
    MoUpdateQuery start;
    if (distance(start, qs.back()) < distance(start, qs.front())) reverse(qs.begin(), qs.end());
    for (size_t i = 0; i + 2 < qs.size(); ++i) {
        const auto &a = i ? qs[i - 1] : start;
        auto &b = qs[i], &c = qs[i + 1], &d = qs[i + 2];
        if (distance(a, c) + distance(b, d) < distance(a, b) + distance(c, d)) swap(b, c);
    }
    return qs;
}
}

template<class AddLeft, class AddRight, class EraseLeft, class EraseRight,
         class Apply, class Undo, class Output>
void mo_with_updates_solve(int n, const vector<MoUpdateQuery> &queries,
                           AddLeft add_left, AddRight add_right, EraseLeft erase_left,
                           EraseRight erase_right, Apply apply, Undo undo, Output output,
                           int bucket_size = 0) {
    assert(n >= 0);
    assert(all_of(queries.begin(), queries.end(), [&](const auto &q) {
        return 0 <= q.l && q.l <= q.r && q.r <= n && q.t >= 0;
    }));
    auto qs = mo_update_detail::order(n, queries, bucket_size);
    int l = 0, r = 0, t = 0;
    for (auto q : qs) {
        while (t < q.t) apply(t++, l, r);
        while (q.t < t) undo(--t, l, r);
        while (q.l < l) add_left(--l);
        while (r < q.r) add_right(r++);
        while (l < q.l) erase_left(l++);
        while (q.r < r) erase_right(--r);
        output(q.no);
    }
}

template<class Add, class Erase, class Apply, class Undo, class Output>
void mo_with_updates_solve(int n, const vector<MoUpdateQuery> &queries, Add add, Erase erase,
                           Apply apply, Undo undo, Output output, int bucket_size = 0) {
    mo_with_updates_solve<Add&, Add&, Erase&, Erase&, Apply&, Undo&, Output&>(
        n, queries, add, add, erase, erase, apply, undo, output, bucket_size);
}

#endif

/**
 * @brief 1点更新付きMo
 */
