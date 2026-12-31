#define STANDALONE

#include <algorithm>
#include <cassert>
#include <limits>
#include <map>
#include <numeric>
#include <random>
#include <set>
#include <utility>
#include <vector>
using namespace std;

#include <ext/pb_ds/assoc_container.hpp>
#include <ext/pb_ds/tree_policy.hpp>
using namespace __gnu_pbds;

using ll = long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../datastructure/ordered_set/order_statistic_tree.cpp"

template<class Compare>
inline vector<int> sorted_values(vector<int> a, Compare comp) {
    sort(a.begin(), a.end(), comp);
    return a;
}

template<class Compare>
inline int brute_order_of_key(const vector<int>& a, int x, Compare comp) {
    int res = 0;
    for (int y : a) {
        if (comp(y, x)) ++res;
    }
    return res;
}

template<class Compare>
inline void verify_multiset_state(const OrderStatisticTree<int, Compare, ll>& st, const vector<int>& cur, Compare comp) {
    vector<int> ord = sorted_values(cur, comp);
    assert(st.size() == (int)cur.size());
    assert(st.empty() == cur.empty());

    for (int x = -20; x <= 20; ++x) {
        int cnt = count(cur.begin(), cur.end(), x);
        assert(st.count(x) == cnt);
        assert(st.contains(x) == (cnt > 0));
        assert(st.order_of_key(x) == brute_order_of_key(cur, x, comp));
    }
    ll prefix = 0;
    assert(st.sum_k(-1) == 0 && st.sum_k(0) == 0);
    for (int k = 0; k < (int)ord.size(); ++k) {
        assert(st.find_by_order(k) == ord[k]);
        prefix += ord[k];
        assert(st.sum_k(k + 1) == prefix);
    }
    assert(st.total_sum() == prefix && st.sum_k(st.size() + 1) == prefix);
}

inline void self_check_multiset() {
    mt19937 rng(0);
    for (int tc = 0; tc < 300; ++tc) {
        vector<int> cur(tc % 70);
        for (int& x : cur) x = int(rng() % 31) - 15;
        if (tc % 4 == 0) sort(cur.begin(), cur.end());
        if (tc % 4 == 1) sort(cur.rbegin(), cur.rend());
        if (tc % 4 == 2) fill(cur.begin(), cur.end(), 7);
        OrderStatisticTree<int, less<int>, ll> asc(cur);
        OrderStatisticTree<int, greater<int>, ll> desc(cur);
        asc.reserve(256);
        desc.reserve(256);
        verify_multiset_state(asc, cur, less<int>());
        verify_multiset_state(desc, cur, greater<int>());

        for (int step = 0; step < 200; ++step) {
            int op = rng() % 3;
            int x = (int)(rng() % 31) - 15;
            if (op <= 1) {
                asc.insert(x);
                desc.insert(x);
                cur.push_back(x);
            } else {
                bool ok1 = asc.erase_one(x);
                bool ok2 = desc.erase_one(x);
                auto it = find(cur.begin(), cur.end(), x);
                bool ok3 = it != cur.end();
                if (ok3) cur.erase(it);
                assert(ok1 == ok2);
                assert(ok2 == ok3);
            }

            verify_multiset_state(asc, cur, less<int>());
            verify_multiset_state(desc, cur, greater<int>());
        }
    }
}

inline void self_check_pbds_like_unique_keys() {
    mt19937 rng(1);
    using Key = pair<int, int>;
    using PbdsTree = tree<Key, null_type, less<Key>, rb_tree_tag, tree_order_statistics_node_update>;

    OrderStatisticTree<Key> st;
    PbdsTree pbds;
    st.reserve(1000);
    vector<Key> live;

    for (int step = 0; step < 1000; ++step) {
        int op = rng() % 4;
        if (op <= 1 || live.empty()) {
            Key key((int)(rng() % 101) - 50, step);
            st.insert(key);
            pbds.insert(key);
            live.push_back(key);
        } else {
            int idx = rng() % live.size();
            Key key = live[idx];
            bool erased = st.erase_one(key);
            auto removed = pbds.erase(key);
            assert(erased && removed == 1);
            live.erase(live.begin() + idx);
        }

        assert(st.size() == (int)pbds.size());
        for (int k = 0; k < st.size(); ++k) {
            assert(st.find_by_order(k) == *pbds.find_by_order(k));
        }
        for (int rep = 0; rep < 16; ++rep) {
            Key key((int)(rng() % 111) - 55, (int)(rng() % 1200));
            assert(st.order_of_key(key) == (int)pbds.order_of_key(key));
        }
    }
}

template<bool Reverse>
struct GroupCompare {
    map<pair<int, int>, int> *calls;
    bool operator()(const pair<int, int> &a, const pair<int, int> &b) const {
        ++(*calls)[{a.first, b.first}];
        return Reverse ? a.first > b.first : a.first < b.first;
    }
};

template<bool Reverse>
inline void self_check_comparisons() {
    map<pair<int, int>, int> calls;
    OrderStatisticTree<pair<int, int>, GroupCompare<Reverse>> st(GroupCompare<Reverse>{&calls});
    vector<int> values;
    mt19937 rng(251);
    auto check_calls = [&] {
        for (auto [args, count] : calls) assert(count <= (args.first == args.second ? 2 : 1));
    };
    for (int step = 0; step < 2000; ++step) {
        int x = int(rng() % 61) - 30;
        calls.clear();
        if (rng() % 3) {
            st.insert({x, step});
            check_calls();
            values.push_back(x);
        } else {
            auto it = find(values.begin(), values.end(), x);
            bool exists = it != values.end();
            bool erased = st.erase_one({x, -step - 1});
            assert(erased == exists);
            check_calls();
            if (exists) values.erase(it);
        }
        calls.clear();
        assert(st.count({x, -step - 1}) == count(values.begin(), values.end(), x));
        check_calls();
        assert(st.size() == int(values.size()));
        int rank = count_if(values.begin(), values.end(), [&](int y) { return Reverse ? y > x : y < x; });
        assert(st.order_of_key({x, -1}) == rank);
        if (step % 17 == 0) {
            auto sorted = values;
            sort(sorted.begin(), sorted.end());
            if (Reverse) reverse(sorted.begin(), sorted.end());
            for (int i = 0; i < int(sorted.size()); ++i) assert(st.find_by_order(i).first == sorted[i]);
        }
    }
}

template<bool Reverse>
inline void self_check_bulk_representatives() {
    using Key = pair<int, int>;
    map<Key, int> calls;
    GroupCompare<Reverse> comp{&calls};
    mt19937 rng(333);
    for (int tc = 0; tc < 60; ++tc) {
        vector<Key> values;
        for (int i = 0; i < tc; ++i) values.emplace_back(int(rng() % 9), i);
        if (tc % 3 == 0) stable_sort(values.begin(), values.end(), comp);
        OrderStatisticTree<Key, GroupCompare<Reverse>> bulk(values, comp);
        OrderStatisticTree<Key, GroupCompare<Reverse>> incremental(comp);
        for (const auto& x : values) incremental.insert(x);
        for (int step = 0; step < 150; ++step) {
            assert(bulk.size() == incremental.size());
            for (int i = 0; i < bulk.size(); ++i) {
                assert(bulk.find_by_order(i) == incremental.find_by_order(i));
            }
            Key key(int(rng() % 9), tc + step);
            assert(bulk.count(key) == incremental.count(key));
            assert(bulk.order_of_key(key) == incremental.order_of_key(key));
            if (rng() % 3 == 0) {
                bulk.insert(key);
                incremental.insert(key);
            } else {
                bool a = bulk.erase_one(key);
                bool b = incremental.erase_one(key);
                assert(a == b);
            }
        }
        while (!bulk.empty()) {
            Key key = bulk.find_by_order(0);
            bool a = bulk.erase_one(key);
            bool b = incremental.erase_one(key);
            assert(a && b);
        }
        assert(incremental.empty());
        bulk.insert({10, 20});
        assert(bulk.find_by_order(0) == Key(10, 20));
    }
}

struct MagnitudeOrder {
    bool descending;
    explicit MagnitudeOrder(bool descending) : descending(descending) {}
    bool operator()(int a, int b) const {
        return descending ? abs(a) > abs(b) : abs(a) < abs(b);
    }
};

inline void self_check_summed_tree_values() {
    using Tree = OrderStatisticTree<int, MagnitudeOrder, ll>;
    Tree a({-5, 2, 5, 1000000000, 1000000000, 1000000000}, MagnitudeOrder(true));
    assert(a.find_by_order(3) == -5 && a.find_by_order(4) == -5);
    assert(a.sum_k(4) == 2999999995LL && a.total_sum() == 2999999992LL);
    Tree b = a;
    bool erased = b.erase_one(5);
    assert(erased && b.sum_k(4) == 2999999995LL);
    erased = b.erase_one(-5);
    assert(erased);
    b.insert(5);
    assert(b.sum_k(4) == 3000000005LL && a.count(5) == 2);

    Tree c({1, -3}, MagnitudeOrder(false));
    std::swap(b, c);
    assert(b.find_by_order(0) == 1 && c.find_by_order(0) == 1000000000);
    vector<Tree> groups;
    groups.push_back(std::move(c));
    groups.push_back(b);
    assert(groups.front().total_sum() == 3000000007LL);
    assert(groups.back().total_sum() == -2);
    assert(c.empty() && c.total_sum() == 0);
    c.insert(3);
    c.insert(9);
    assert(c.find_by_order(0) == 9);
    c = a;
    assert(c.total_sum() == a.total_sum());
    a = std::move(b);
    assert(a.find_by_order(0) == 1 && b.empty() && b.sum_k(2) == 0);
    b.insert(6);
    b.insert(1);
    assert(b.find_by_order(0) == 1);
}

inline void self_check_pages() {
    mt19937 rng(727);
    for (int n : {0, 1, 6, 7, 8, 14, 15, 16, 17, 23, 24, 25, 39, 40, 41, 224, 225, 226, 1520, 1521, 1522, 3375, 50625}) {
        vector<int> a(n);
        iota(a.begin(), a.end(), -n / 2);
        OrderStatisticTree<int, less<int>, ll> st(a);
        for (int i = 0; i < 20; ++i) {
            st.insert(n);
            st.insert(-n - 1);
            assert(st.find_by_order(0) == -n - 1 && st.find_by_order(n + 1) == n);
            bool left = st.erase_one(-n - 1);
            bool right = st.erase_one(n);
            assert(left && right);
        }
        for (int pass = 0; pass < 2; ++pass) {
            verify_multiset_state(st, a, less<int>());
            shuffle(a.begin(), a.end(), rng);
            ll sum = st.total_sum();
            for (int x : a) {
                bool erased = st.erase_one(x);
                sum -= x;
                assert(erased && !st.contains(x) && st.total_sum() == sum);
            }
            assert(st.empty() && st.sum_k(1) == 0);
            for (int x : a) st.insert(x);
        }
    }

    ll lo = numeric_limits<ll>::min(), hi = numeric_limits<ll>::max();
    OrderStatisticTree<ll, less<ll>, ll> wide(vector<ll>{hi, lo});
    assert(wide.total_sum() == -1 && wide.sum_k(1) == lo && wide.order_of_key(hi) == 1);
    bool erased = wide.erase_one(lo);
    assert(erased && wide.total_sum() == hi);

    OrderStatisticTree<int, less<int>, ll> repeated(vector<int>(100000, 7));
    assert(repeated.size() == 100000 && repeated.count(7) == 100000);
    assert(repeated.find_by_order(99999) == 7 && repeated.sum_k(50000) == 350000);
}

inline void self_check_indirect_keys() {
    struct Key {
        int group, id;
        Key(int g, int i) : group(g), id(i) {}
        bool operator<(const Key& other) const { return group < other.group; }
        explicit operator ll() const { return id; }
    };
    vector<Key> a;
    for (int i = 0; i < 6000; ++i) a.emplace_back(i % 2000, i);
    OrderStatisticTree<Key, less<Key>, ll> st(std::move(a));
    auto copy = st;
    for (int i = 0; i < 2000; ++i) {
        assert(st.count({i, -1}) == 3 && st.find_by_order(3 * i + 2).id == i);
        assert(st.sum_k(3 * i) == 3LL * i * (i - 1) / 2);
        for (int j = 0; j < 3; ++j) {
            bool erased = copy.erase_one({i, -1});
            assert(erased);
        }
        copy.insert({i + 2000, -i});
    }
    auto moved = std::move(copy);
    assert(copy.empty() && moved.total_sum() == -1999000);
    copy.insert({0, 42});
    assert(copy.sum_k(1) == 42 && moved.find_by_order(1999).id == -1999);
    assert(st.total_sum() == 5997000);
}

template<class Compare>
inline void check_extreme_keys(Compare comp) {
    constexpr int lo = numeric_limits<int>::min(), hi = numeric_limits<int>::max();
    mt19937 rng(4819);
    vector<int> a(5000);
    iota(a.begin(), a.end(), -2500);
    a.insert(a.end(), {lo, hi, hi, lo, lo + 1, hi - 1});
    shuffle(a.begin(), a.end(), rng);
    OrderStatisticTree<int, Compare, ll> st(a);
    sort(a.begin(), a.end(), comp);
    for (int step = 0; step < 20000; ++step) {
        int x = step % 5 == 0 ? lo : step % 5 == 1 ? hi : int(rng() % 9001) - 4500;
        auto it = lower_bound(a.begin(), a.end(), x, comp);
        if ((rng() & 1) || a.empty()) {
            st.insert(x);
            a.insert(it, x);
        } else {
            bool found = it != a.end() && *it == x;
            bool erased = st.erase_one(x);
            assert(erased == found);
            if (found) a.erase(it);
        }
        for (int y : {lo, hi, x}) {
            auto [l, r] = equal_range(a.begin(), a.end(), y, comp);
            assert(st.count(y) == r - l && st.order_of_key(y) == l - a.begin());
        }
        if (a.empty()) continue;
        int k = rng() % a.size();
        assert(st.find_by_order(k) == a[k]);
        if (step % 113 == 0) verify_multiset_state(st, a, comp);
    }
    while (!a.empty()) {
        bool erased = st.erase_one(a.back());
        assert(erased);
        a.pop_back();
    }
    assert(st.empty());
    for (int i = 0; i < 3000; ++i) st.insert(i);
    st.insert(lo);
    st.insert(hi);
    assert(st.count(lo) == 1 && st.count(hi) == 1);
}

int main() {
    check_extreme_keys(less<int>());
    check_extreme_keys(greater<int>());
    self_check_multiset();
    self_check_pages();
    self_check_indirect_keys();
    self_check_summed_tree_values();
    self_check_pbds_like_unique_keys();
    self_check_comparisons<false>();
    self_check_comparisons<true>();
    self_check_bulk_representatives<false>();
    self_check_bulk_representatives<true>();
}
