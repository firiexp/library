#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/range_statistics/point_set_range_frequency.cpp"

inline void check_transitions() {
    mt19937 rng(59431);
    for (int n : {8192, 8193, 300001}) {
        vector<long long> v(n);
        for (int i = 0; i < n; ++i) v[i] = n == 8192 ? i % 128 : i;
        PointSetRangeFrequency<long long> rf(v);
        auto verify = [&](int l, int r, long long x) {
            assert(rf.freq(l, r, x) == count(v.begin() + l, v.begin() + r, x));
        };
        int m = min(n, 9000);
        vector<int> order(m);
        iota(order.begin(), order.end(), 0);
        for (int round = 0; round < 4; ++round) {
            shuffle(order.begin(), order.end(), rng);
            for (int p : order) {
                long long x = round == 0 ? LLONG_MIN : round == 1 ? (long long)p << 33 :
                              round == 2 ? LLONG_MAX - p % 7 : p % 1024;
                long long y = v[p];
                rf.set(p, x);
                v[p] = x;
                if (p % 31 == 0) {
                    int l = rng() % (m + 1), r = rng() % (m + 1);
                    if (l > r) swap(l, r);
                    verify(l, r, x);
                    verify(l, r, y);
                    verify(l, r, LLONG_MIN);
                }
            }
            for (long long x : {0LL, 63LL, 64LL, LLONG_MIN, LLONG_MAX}) verify(0, n, x);
        }
    }
}

int main() {
    check_transitions();
    PointSetRangeFrequency<bool> bits({true, false});
    static_assert(is_same_v<decltype(bits.get(0)), bool>);
    const auto before = bits.get(0);
    assert(before && bits.freq(0, 2, true) == 1);
    bits.set(0, false);
    assert(before && !bits.get(0) && bits.freq(0, 2, false) == 2);

    PointSetRangeFrequency<long long> empty({});
    assert(empty.size() == 0);
    assert(empty.freq(0, 0, 1) == 0);
    vector<long long> a{LLONG_MIN, 7, 7, LLONG_MAX};
    PointSetRangeFrequency<long long> rf(a);
    auto check = [&] {
        assert(rf.size() == (int)a.size());
        for (int l = 0; l <= (int)a.size(); ++l) {
            for (int r = l; r <= (int)a.size(); ++r) {
                for (long long x : {LLONG_MIN, -1LL, 7LL, 99LL, LLONG_MAX}) {
                    assert(rf.freq(l, r, x) == count(a.begin() + l, a.begin() + r, x));
                }
            }
        }
        for (int i = 0; i < (int)a.size(); ++i) assert(rf.get(i) == a[i]);
    };
    check();
    for (auto [p, x] : vector<pair<int, long long>>{{1, 7}, {0, 99}, {3, LLONG_MIN}, {2, -1}}) {
        rf.set(p, x);
        a[p] = x;
        check();
    }
    PointSetRangeFrequency<string> words({"a", "bb", "a"});
    static_assert(is_same_v<decltype(words.get(0)), const string&>);
    const auto& first = words.get(0);
    assert(first == "a");
    words.set(0, words.get(1));
    assert(first == "bb" && &first == &words.get(0));
    assert(words.freq(0, 3, "bb") == 2);
    assert(words.freq(0, 3, "a") == 1);

    struct Key {
        int value, id;
        bool operator<(const Key& x) const { return value < x.value; }
    };
    PointSetRangeFrequency<Key> keys({{1, 0}, {2, 1}, {1, 2}});
    keys.set(0, keys.get(2));
    assert(keys.get(0).id == 0);
    keys.set(1, keys.get(2));
    assert(keys.get(1).id == 2);
    assert(keys.freq(0, 3, {1, 3}) == 3);

    PointSetRangeFrequency<int> churn(vector<int>(64, 0));
    for (int i = 1; i <= 4096; ++i) {
        int p = i % churn.size();
        churn.set(p, i);
        assert(churn.freq(0, 64, i - 64) == 0);
        assert(churn.freq(p, p + 1, i) == 1);
    }
    for (int i = 1; i < 64; ++i) churn.set(i, churn.get(0));
    assert(churn.freq(1, 63, 4096) == 62);

    mt19937 rng(406);
    for (int n : {63, 64, 65, 127, 128, 129, 4096, 4097}) {
        vector<int> values(n, -1);
        PointSetRangeFrequency<int> tree(values);
        auto verify = [&](int l, int r, int x) {
            assert(tree.freq(l, r, x) == count(values.begin() + l, values.begin() + r, x));
        };
        verify(0, n, -1);
        verify(n, n, -1);
        for (int round = 0; round < 3; ++round) {
            for (int i = 0; i < n; ++i) {
                int x = round == 0 ? i : round == 1 ? i % 5 : -1;
                tree.set(i, x);
                values[i] = x;
                int l = rng() % (n + 1), r = rng() % (n + 1);
                if (l > r) swap(l, r);
                verify(l, r, -1);
                verify(l, r, x);
            }
            verify(0, n, -1);
        }
    }
    for (int tc = 0; tc < 200; ++tc) {
        int n = 1 + rng() % (tc < 100 ? 80 : 1200);
        vector<long long> values(n);
        for (auto& x : values) x = int(rng() % 11) - 5;
        PointSetRangeFrequency<long long> tree(values);
        int last = 0;
        for (int step = 0; step < 500; ++step) {
            if (rng() % 2 == 0) {
                int p = rng() % n;
                if (step % 5 == 0) {
                    int q = step % 10 == 0 ? p : rng() % n;
                    tree.set(p, tree.get(q));
                    values[p] = values[q];
                } else {
                    long long x = (long long)rng() + last;
                    tree.set(p, x);
                    values[p] = x;
                }
                assert(tree.get(p) == values[p]);
            } else {
                int l = rng() % (n + 1), r = rng() % (n + 1);
                if (l > r) swap(l, r);
                long long x = rng() % 2 ? values[rng() % n] : -10LL;
                last = tree.freq(l, r, x);
                assert(last == count(values.begin() + l, values.begin() + r, x));
            }
        }
    }
}
