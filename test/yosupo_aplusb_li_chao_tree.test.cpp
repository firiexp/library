#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
template<class T> inline constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;
using ll = long long;

#include "../util/basic/fastio.cpp"
#include "../datastructure/cht/li_chao_tree.cpp"

inline void check_id(int actual, int expected) {
    assert(actual == expected);
}

template<bool get_max>
inline void check_limits() {
    const ll inf = INF<ll>;
    const ll empty = get_max ? -inf : inf;
    for (ll value : {0LL, inf, -inf, inf + 1, -inf - 1,
                     3000000000000000000LL, -3000000000000000000LL,
                     LLONG_MAX, -LLONG_MAX, LLONG_MIN}) {
        LiChaoTree<ll, get_max> offline({-2, 0, 2});
        OnlineLiChaoTree<ll, get_max> online(-2, 3);
        assert(offline.query(0) == empty && online.query(0) == empty);
        assert(offline.query_with_id(0).second == -1 && online.query_with_id(0).second == -1);
        check_id(offline.add_segment(0, value, 0, 1), 0);
        check_id(online.add_segment(0, value, 0, 1), 0);
        assert(offline.query(0) == value && online.query(0) == value);
        assert(offline.query_with_id(0) == make_pair(value, 0));
        assert(online.query_with_id(0) == make_pair(value, 0));
        for (ll x : {-2LL, 2LL}) {
            assert(offline.query(x) == empty && online.query(x) == empty);
            assert(offline.query_with_id(x).second == -1 && online.query_with_id(x).second == -1);
        }
        check_id(offline.add_line(0, value), 1);
        check_id(online.add_line(0, value), 1);
        for (ll x : {-2LL, 0LL, 2LL}) {
            assert(offline.query(x) == value && online.query(x) == value);
            auto expected = make_pair(value, x == 0 ? 0 : 1);
            assert(offline.query_with_id(x) == expected && online.query_with_id(x) == expected);
        }
    }
    LiChaoTree<ll, get_max> empty_tree({});
    check_id(empty_tree.add_line(0, 1), 0);
    check_id(empty_tree.add_segment(1, 0, -2, 2), 1);
    assert(empty_tree.query(0) == empty);
    assert(empty_tree.query_with_id(0).second == -1);
    LiChaoTree<ll, get_max> single({0, 0});
    OnlineLiChaoTree<ll, get_max> single_online(0, 1);
    check_id(single.add_segment(0, 0, 0, 0), 0);
    check_id(single_online.add_segment(0, 0, 0, 0), 0);
    assert(single.query(0) == empty && single_online.query(0) == empty);
    check_id(single.add_line(0, 7), 1);
    check_id(single_online.add_line(0, 7), 1);
    assert(single.query(0) == 7 && single_online.query(0) == 7);
    assert(single.query_with_id(0) == make_pair(7LL, 1));
    assert(single_online.query_with_id(0) == make_pair(7LL, 1));
    assert(single.query(1) == empty);
    assert(single.query_with_id(1).second == -1);
    single.add_line(0, LLONG_MIN);
    single_online.add_line(0, LLONG_MIN);
    auto expected = get_max ? make_pair(7LL, 1) : make_pair(LLONG_MIN, 2);
    assert(single.query_with_id(0) == expected);
    assert(single_online.query_with_id(0) == expected);
}

template<bool get_max>
inline void check_wide_domain() {
    const vector<ll> xs = {LLONG_MIN, LLONG_MIN + 1, -2, -1, 0, 1, 2, LLONG_MAX - 2, LLONG_MAX - 1};
    LiChaoTree<ll, get_max> offline(xs);
    OnlineLiChaoTree<ll, get_max> online(LLONG_MIN, LLONG_MAX);
    vector<array<ll, 5>> lines;
    auto insert = [&](ll a, ll b, ll l, ll r, int id) {
        lines.push_back({a, b, l, r, id});
        check_id(offline.add_segment(a, b, l, r, id), id);
        check_id(online.add_segment(a, b, l, r, id), id);
        for (ll x : xs) {
            pair<ll, int> best{get_max ? -INF<ll> : INF<ll>, -1};
            for (auto [m, c, left, right, i] : lines) {
                if (left <= x && x < right) {
                    ll y = m * x + c;
                    if (best.second == -1 || (get_max ? y > best.first : y < best.first)
                        || (y == best.first && i < best.second)) best = {y, int(i)};
                }
            }
            assert(offline.query_with_id(x) == best);
            assert(online.query_with_id(x) == best);
        }
    };
    insert(LLONG_MIN, 0, 0, 2, INT_MAX);
    insert(LLONG_MAX, 0, -1, 2, 7);
    insert(1, 0, LLONG_MIN, LLONG_MAX, 6);
    insert(0, 0, LLONG_MIN, LLONG_MAX, 5);
    insert(-1, 0, LLONG_MIN + 1, LLONG_MAX, 4);
    insert(0, LLONG_MAX, LLONG_MAX - 1, LLONG_MAX, 3);
    insert(0, LLONG_MIN, LLONG_MIN, LLONG_MIN + 1, 2);
    insert(1, 0, LLONG_MIN, LLONG_MAX, 1);
    insert(0, 0, -1, 2, 0);
}

template<bool get_max>
inline void check_ties() {
    const ll inf = INF<ll>;
    const vector<array<ll, 4>> lines = {
        {0, 0, -4, 5}, {1, 0, -4, 5}, {-1, 0, -4, 5},
        {0, 0, -4, 5}, {0, 0, 0, 1}, {1, -1, 1, 5}
    };
    vector<int> order = {0, 1, 2, 3, 4, 5};
    do {
        LiChaoTree<ll, get_max> offline({-4, -3, -2, -1, 0, 1, 2, 3, 4});
        OnlineLiChaoTree<ll, get_max> online(-4, 5);
        for (int id = 0; id < 6; ++id) {
            auto [a, b, l, r] = lines[order[id]];
            if (order[id] < 4) {
                check_id(offline.add_line(a, b), id);
                check_id(online.add_line(a, b), id);
            } else {
                check_id(offline.add_segment(a, b, l, r), id);
                check_id(online.add_segment(a, b, l, r), id);
            }
            for (ll x = -4; x <= 4; ++x) {
                optional<pair<ll, int>> expected;
                for (int j = 0; j <= id; ++j) {
                    auto [a, b, l, r] = lines[order[j]];
                    if (x < l || r <= x) continue;
                    ll value = a * x + b;
                    if (!expected || (get_max ? value > expected->first : value < expected->first)) {
                        expected = make_pair(value, j);
                    }
                }
                assert(offline.query_with_id(x) == expected.value_or(make_pair(get_max ? -inf : inf, -1)) && online.query_with_id(x) == expected.value_or(make_pair(get_max ? -inf : inf, -1)));
            }
        }
    } while (next_permutation(order.begin(), order.end()));
}

template<bool get_max>
inline void check_pruning() {
    const ll sign = get_max ? -1 : 1;
    LiChaoTree<ll, get_max> clipped({-1, 0, 1, 1, 4, 7});
    check_id(clipped.add_segment(LLONG_MIN, LLONG_MAX, LLONG_MIN, -1), 0);
    check_id(clipped.add_segment(LLONG_MAX, LLONG_MIN, 8, LLONG_MAX), 1);
    check_id(clipped.add_segment(0, sign, LLONG_MIN, 0), 2);
    check_id(clipped.add_segment(0, sign * 2, 1, LLONG_MAX), 3);
    assert(clipped.query_with_id(-1) == make_pair(sign, 2));
    assert(clipped.query_with_id(0).second == -1);
    assert(clipped.query_with_id(7) == make_pair(sign * 2, 3));
    check_id(clipped.add_segment(0, 0, LLONG_MIN, LLONG_MAX), 4);
    for (int x : {-1, 0, 1, 4, 7}) assert(clipped.query_with_id(x) == make_pair(0LL, 4));
    OnlineLiChaoTree<ll, get_max> dominated(-1000000000LL, 1000000001LL);
    dominated.add_line(0, 0);
    for (int i = 0; i < 1000; ++i) {
        dominated.add_segment(sign, sign * i, -i, 1);
        dominated.add_segment(-sign, sign * i, 0, i + 1);
        dominated.add_line(0, 0);
        dominated.add_line(sign * (i % 7), sign * (10000000000LL + i));
        dominated.add_segment(0, sign, -1000000000LL, 1000000001LL);
    }
    assert(dominated.nodes.size() == 1);
    dominated.add_line(0, -sign);
    assert(dominated.nodes.size() == 1);
    for (ll x : {-1000000000LL, 0LL, 1000000000LL}) assert(dominated.query(x) == -sign);
    OnlineLiChaoTree<ll, get_max> partial(-4, 5);
    partial.add_line(0, 0);
    partial.add_segment(sign, sign, -2, 4);
    partial.add_segment(-sign, sign, -3, 3);
    partial.add_segment(0, -sign, -2, 3);
    partial.add_segment(0, -sign, -2, 3);
    for (ll x = -4; x <= 4; ++x) {
        int id = x == -2 ? 1 : x == 2 ? 2 : abs(x) < 2 ? 3 : 0;
        assert(partial.query_with_id(x) == make_pair(id ? -sign : 0LL, id));
    }
    OnlineLiChaoTree<ll, get_max> replaced(0, 1024);
    replaced.add_segment(0, 0, 1, 2);
    int left = 0, right = 0;
    for (int i = 1; i <= 4096; ++i) {
        bool a = i % 4 != 0, b = i % 4 != 2;
        replaced.add_segment(sign, -sign * i, a ? 96 : 512, b ? 928 : 512);
        if (a) left = i;
        if (b) right = i;
        for (int x : {96, 511, 512, 927}) {
            int id = x < 512 ? left : right;
            assert(replaced.query_with_id(x) == make_pair(sign * (x - id), id));
        }
    }
    assert(replaced.nodes.size() == 3 && replaced.pending.size() <= 3);
    assert(replaced.query_with_id(1) == make_pair(0LL, 0));
    assert(replaced.query_with_id(95).second == -1 && replaced.query_with_id(928).second == -1);
    OnlineLiChaoTree<ll, get_max> crossing(0, 1001);
    for (ll i = 0; i <= 1000; ++i) crossing.add_line(sign * (-2 * i), sign * i * i);
    for (ll x = 0; x <= 1000; ++x) assert(crossing.query(x) == -sign * x * x);
    OnlineLiChaoTree<ll, get_max> endpoint(0, 9);
    endpoint.add_line(0, 0);
    endpoint.add_line(-sign, 7 * sign);
    assert(endpoint.query(0) == 0 && endpoint.query(8) == -sign);
}

template<bool get_max>
inline void check_random() {
    struct Line {
        ll a, b, l, r;
    };
    const ll inf = INF<ll>;
    mt19937 rng(100 + get_max);
    for (int tc = 0; tc < 200; ++tc) {
        vector<ll> xs;
        for (ll x = -16; x <= 16; ++x)
            if (rng() % 3 != 0) xs.push_back(x);
        shuffle(xs.begin(), xs.end(), rng);
        if (!xs.empty()) xs.push_back(xs[0]);
        LiChaoTree<ll, get_max> offline(xs);
        OnlineLiChaoTree<ll, get_max> online(-16, 17);
        vector<Line> lines;
        for (int op = 0; op < 100; ++op) {
            ll a = int(rng() % 17) - 8;
            ll b = int(rng() % 101) - 50;
            if (op % 3 == 0) b += 3000000000000000000LL;
            if (op % 3 == 1) b -= 3000000000000000000LL;
            ll l = int(rng() % 41) - 20, r = int(rng() % 41) - 20;
            if (rng() % 3 == 0) {
                l = -16;
                r = 17;
                check_id(offline.add_line(a, b), op);
                check_id(online.add_line(a, b), op);
            } else {
                check_id(offline.add_segment(a, b, l, r), op);
                check_id(online.add_segment(a, b, l, r), op);
            }
            lines.push_back({a, b, l, r});
            for (ll x = -16; x <= 16; ++x) {
                optional<pair<ll, int>> expected;
                for (int id = 0; id <= op; ++id) {
                    const auto &line = lines[id];
                    if (x < line.l || line.r <= x) continue;
                    ll y = line.a * x + line.b;
                    if (!expected || (get_max ? y > expected->first : y < expected->first)) {
                        expected = make_pair(y, id);
                    }
                }
                ll value = expected ? expected->first : (get_max ? -inf : inf);
                assert(online.query(x) == value);
                assert(online.query_with_id(x) == expected.value_or(make_pair(get_max ? -inf : inf, -1)));
                if (find(xs.begin(), xs.end(), x) == xs.end()) {
                    value = get_max ? -inf : inf;
                    expected = nullopt;
                }
                assert(offline.query(x) == value);
                assert(offline.query_with_id(x) == expected.value_or(make_pair(get_max ? -inf : inf, -1)));
            }
        }
    }
}

int main() {
    check_limits<false>();
    check_limits<true>();
    check_wide_domain<false>();
    check_wide_domain<true>();
    check_ties<false>();
    check_ties<true>();
    check_pruning<false>();
    check_pruning<true>();
    check_random<false>();
    check_random<true>();
}
