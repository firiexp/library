#ifndef FIRIEXP_LIBRARY_UTIL_OFFLINE_OFFLINE_TIME_INTERVALS_CPP
#define FIRIEXP_LIBRARY_UTIL_OFFLINE_OFFLINE_TIME_INTERVALS_CPP

class OfflineTimeIntervals {
    struct Interval {
        int l, r, id;
    };
    int q;
    vector<Interval> intervals;

public:
    explicit OfflineTimeIntervals(int q) : q(q) { assert(q >= 0); }

    void add_interval(int l, int r, int event_id) {
        assert(0 <= l && l <= r && r <= q);
        if (l < r) intervals.push_back({l, r, event_id});
    }

    template<class Snapshot, class Apply, class Rollback, class Answer>
    void run(Snapshot snapshot, Apply apply, Rollback rollback, Answer answer) const {
        if (q == 0) return;
        vector<int> cuts;
        vector<Interval> compact;
        if (intervals.size() <= size_t(q) / 16) {
            cuts.reserve(2 * intervals.size() + 2);
            cuts.push_back(0);
            cuts.push_back(q);
            for (auto e : intervals) {
                cuts.push_back(e.l);
                cuts.push_back(e.r);
            }
            sort(cuts.begin(), cuts.end());
            cuts.erase(unique(cuts.begin(), cuts.end()), cuts.end());
            auto index = [&](int t) { return int(lower_bound(cuts.begin(), cuts.end(), t) - cuts.begin()); };
            compact.reserve(intervals.size());
            for (auto e : intervals) compact.push_back({index(e.l), index(e.r), e.id});
        }
        const auto &list = cuts.empty() ? intervals : compact;
        size_t n = cuts.empty() ? size_t(q) : cuts.size() - 1;
        using U = unsigned long long;
        U base = 1;
        while (base < n) base *= 2;
        auto index = [&](int t) {
            U x = base + t;
            return x < 2 * n ? x : 2 * (x - n);
        };
        auto decompose = [&](const Interval &e, auto visit) {
            U l = index(e.l), r = index(e.r);
#if defined(__GNUC__) || defined(__clang__)
            while (l + (l & -l) <= r) {
                visit(l >> __builtin_ctzll(l));
                l += l & -l;
            }
            while (l < r) {
                visit((r >> __builtin_ctzll(r)) - 1);
                r &= r - 1;
            }
#else
            while (l < r) {
                if (l & 1) visit(l++);
                if (r & 1) visit(--r);
                l /= 2;
                r /= 2;
            }
#endif
        };
        vector<size_t> offset(2 * n + 1);
        for (const auto &e : list) decompose(e, [&](size_t p) { ++offset[p]; });
        for (size_t i = 1; i < offset.size(); ++i) offset[i] += offset[i - 1];
        vector<int> events(offset.back());
        for (auto it = list.rbegin(); it != list.rend(); ++it)
            decompose(*it, [&](size_t p) { events[--offset[p]] = it->id; });

        int t = 0, leaf = 0;
        auto dfs = [&](auto &&self, size_t p) -> void {
            auto descend = [&] {
                if (p < n) {
                    self(self, 2 * p);
                    self(self, 2 * p + 1);
                } else {
                    int end = cuts.empty() ? t + 1 : cuts[++leaf];
                    while (t < end) answer(t++);
                }
            };
            if (p != 1 && offset[p] == offset[p + 1]) return descend();
            auto state = snapshot();
            for (size_t i = offset[p]; i < offset[p + 1]; ++i) apply(events[i]);
            descend();
            rollback(state);
        };
        dfs(dfs, 1);
    }
};

#endif

/**
 * @brief 追加・削除クエリのオフライン処理
 */
