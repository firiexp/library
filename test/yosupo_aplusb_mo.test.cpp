#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../util/offline/mo.cpp"

void check_sum_and_distinct() {
    mt19937 rng(227);
    for (int tc = 0; tc < 300; ++tc) {
        int n = rng() % 101, count = rng() % 201;
        vector<int> a(n);
        for (int &value : a) value = rng() % 16;
        vector<MoQuery> queries;
        vector<pair<int, int>> expected;
        for (int i = 0; i < count; ++i) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            if (tc % 4 == 1) l = 0;
            if (tc % 4 == 2) r = n;
            if (tc % 4 == 3) l = r = n / 2;
            queries.emplace_back(l, r, -i - 1);
            set<int> distinct(a.begin() + l, a.begin() + r);
            expected.emplace_back(accumulate(a.begin() + l, a.begin() + r, 0), distinct.size());
        }
        const int widths[] = {0, 1, 7, INT_MAX};
        int width = widths[tc / 4 % 4];
        int block = width ? width : max(1, int(n / sqrt(max(1, count))));
        MoQuery::Order order{block};
        auto run = [&](bool symmetric) {
            int sum = 0, distinct = 0, previous = -1;
            vector<int> freq(16), seen(count);
            vector<pair<int, int>> answers(count);
            auto add = [&](int i) {
                sum += a[i];
                distinct += freq[a[i]]++ == 0;
            };
            auto erase = [&](int i) {
                sum -= a[i];
                distinct -= --freq[a[i]] == 0;
            };
            auto output = [&](int no) {
                int i = -no - 1;
                assert(0 <= i && i < count);
                answers[i] = {sum, distinct};
                if (width && previous != -1) assert(!order(queries[i], queries[previous]));
                previous = i;
                ++seen[i];
            };
            if (!symmetric) mo_solve(n, queries, add, add, erase, erase, output, width);
            else if (width) mo_solve(n, queries, add, erase, output, width);
            else mo_solve(n, queries, add, erase, output);
            for (int value : seen) assert(value == 1);
            return answers;
        };
        auto directional = run(false);
        auto symmetric = run(true);
        assert(directional == expected && symmetric == directional);
    }
}

void check_manual_sort() {
    vector<MoQuery> qs{ {0, 2, 0}, {0, 6, 1}, {1, 5, 2}, {2, 6, 3}, {3, 5, 4}, {2, 4, 5} };
    auto ids = [&] {
        vector<int> result;
        for (const auto &q : qs) result.push_back(q.no);
        return result;
    };
    MoQuery::Order one{1}, two{2};
    sort(qs.begin(), qs.end(), two);
    assert(ids() == vector<int>({1, 2, 0, 5, 4, 3}));
    sort(qs.begin(), qs.end(), one);
    assert(ids() == vector<int>({1, 0, 2, 3, 5, 4}));
    reverse(qs.begin(), qs.end());
    sort(qs.begin(), qs.end());
    assert(ids() == vector<int>({1, 0, 2, 3, 5, 4}));
}

void check_shared_callbacks() {
    vector<MoQuery> qs{ {4, 8, 0}, {0, 7, 1}, {3, 6, 2} };
    int added = 0, erased = 0;
    auto counter = [](int &total) {
        return [&total, calls = 0](int) mutable {
            ++calls;
            ++total;
            assert(calls == total);
        };
    };
    mo_solve(8, qs, counter(added), counter(erased), [&](int no) {
        assert(added - erased == qs[no].r - qs[no].l);
    }, 8);
}

void check_directions() {
    mt19937 rng(501);
    for (int tc = 0; tc < 1000; ++tc) {
        int n = tc % 5 ? rng() % 100 : INT_MAX;
        int size = 1 + rng() % 20;
        vector<MoQuery> qs;
        for (int i = 0; i < size; ++i) {
            int l = rng() % (n + 1u), r = rng() % (n + 1u);
            if (i == 0) l = r = n;
            if (i == 1) l = r = 0;
            if (tc % 3 == 1) r = n;
            qs.emplace_back(min(l, r), max(l, r), i);
        }
        for (int w : {1, 2, 31, INT_MAX}) {
            auto ordered = qs;
            mo_detail::order(n, ordered, w);
            assert(is_sorted(ordered.begin(), ordered.end(), MoQuery::Order{w}));
        }
        int w = max(1, (int)(n / sqrt(size)));
        auto cost = [](const vector<MoQuery> &order) {
            long long total = 0;
            MoQuery prev;
            for (auto q : order) {
                total += abs(q.l - prev.l) + (long long)abs(q.r - prev.r);
                prev = q;
            }
            return total;
        };
        auto ordered = qs;
        mo_detail::order(n, ordered, 0);
        vector<int> seen(size);
        for (auto q : ordered) {
            assert(q.l == qs[q.no].l && q.r == qs[q.no].r);
            ++seen[q.no];
        }
        for (int count : seen) assert(count == 1);
        long long actual = cost(ordered);
        for (int mask = 0; mask < (1 << (n / w + 1)); ++mask) {
            sort(qs.begin(), qs.end(), [&](const MoQuery &a, const MoQuery &b) {
                if (a.l / w != b.l / w) return a.l / w < b.l / w;
                if ((mask >> (a.l / w)) & 1) return tie(a.r, a.l) > tie(b.r, b.l);
                return tie(a.r, a.l) < tie(b.r, b.l);
            });
            assert(actual <= cost(qs));
        }
    }
}

int main() {
    check_directions();
    check_manual_sort();
    check_sum_and_distinct();
    check_shared_callbacks();
    mt19937 rng(87);
    for (int tc = 0; tc < 10000; ++tc) {
        int n = rng() % 31, q = rng() % 41;
        vector<int> a(n);
        for (int& x : a) x = rng() % 10;
        vector<MoQuery> qs;
        vector<int> expected(q), seen(q);
        for (int i = 0; i < q; ++i) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            qs.emplace_back(l, r, 3 * i + 7);
            for (int j = l; j < r; ++j)
                for (int k = j + 1; k < r; ++k) expected[i] += a[j] > a[k];
        }
        shuffle(qs.begin(), qs.end(), rng);
        auto original = qs;
        int l = 0, r = 0, inv = 0;
        auto add_left = [&](int i) {
            assert(i == l - 1);
            for (int j = l; j < r; ++j) inv += a[i] > a[j];
            --l;
        };
        auto add_right = [&](int i) {
            assert(i == r);
            for (int j = l; j < r; ++j) inv += a[j] > a[i];
            ++r;
        };
        auto erase_left = [&](int i) {
            assert(l < r && i == l);
            ++l;
            for (int j = l; j < r; ++j) inv -= a[i] > a[j];
        };
        auto erase_right = [&](int i) {
            assert(l < r && i == r - 1);
            --r;
            for (int j = l; j < r; ++j) inv -= a[j] > a[i];
        };
        auto output = [&](int no) {
            assert((no - 7) % 3 == 0);
            int id = (no - 7) / 3;
            assert(0 <= id && id < q);
            assert(inv == expected[id]);
            ++seen[id];
        };
        int width = tc % 3 == 0 ? 0 : tc % 3 == 1 ? 1 : n + 2;
        if (width) mo_solve(n, qs, add_left, add_right, erase_left, erase_right, output, width);
        else mo_solve(n, qs, add_left, add_right, erase_left, erase_right, output);
        assert(qs.size() == original.size());
        for (int i = 0; i < q; ++i) {
            assert(seen[i] == 1);
            assert(tie(qs[i].l, qs[i].r, qs[i].no) == tie(original[i].l, original[i].r, original[i].no));
        }
    }
}
