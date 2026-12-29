#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
template<class T> inline constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;
using ll = long long;

#include "../util/basic/fastio.cpp"
#include "../math/integer/biginteger.cpp"
#include "../datastructure/cht/monotoniccht.cpp"

inline void check_products() {
    MonotonicCHT<ll, false> cht;
    auto check = [&](const array<ll, 6> &v) {
        BigInteger lhs = (BigInteger(v[3]) - v[1]) * (BigInteger(v[2]) - v[4]);
        BigInteger rhs = (BigInteger(v[5]) - v[3]) * (BigInteger(v[0]) - v[2]);
        assert(cht.check({v[0], v[1]}, {v[2], v[3]}, {v[4], v[5]}) == (lhs >= rhs));
    };
    constexpr ll limit = 1LL << 62;
    vector<ll> values{-limit, -limit + 1, -1, 0, 1, limit - 1, limit};
    for (int mask = 0; mask < 117649; ++mask) {
        array<ll, 6> v;
        int cur = mask;
        for (ll &x : v) {
            x = values[cur % 7];
            cur /= 7;
        }
        check(v);
    }
    mt19937_64 rng(130);
    uniform_int_distribution<ll> coefficient(-limit, limit);
    for (int rep = 0; rep < 200000; ++rep) {
        array<ll, 6> v;
        for (ll &x : v) x = coefficient(rng);
        check(v);
    }
}

template<bool get_max>
inline void check_queries() {
    mt19937 rng(130);
    for (int rep = 0; rep < 500; ++rep) {
        vector<pair<ll, ll>> lines;
        for (int i = 0; i < 80; ++i) {
            lines.emplace_back((int)(rng() % 41) - 20, (int)(rng() % 401) - 200);
        }
        sort(lines.begin(), lines.end());
        if (rep & 1) reverse(lines.begin(), lines.end());
        MonotonicCHT<ll, get_max> cht;
        MonotonicCHT<ll, get_max> values_only;
        vector<pair<ll, ll>> added;
        auto brute = [&](ll x) {
            ll best = get_max ? LLONG_MIN : LLONG_MAX;
            for (auto [a, b] : added) {
                best = get_max ? max(best, a * x + b) : min(best, a * x + b);
            }
            return best;
        };
        for (auto [a, b] : lines) {
            cht.add_line(a, b, added.size());
            values_only.add_line(a, b);
            added.emplace_back(a, b);
            ll x = (int)(rng() % 201) - 100;
            assert(cht.query(x) == brute(x));
            assert(values_only.query(x) == brute(x));
            auto [value, id] = cht.query_with_id(x);
            assert(0 <= id && id < int(added.size()));
            assert(value == brute(x) && added[id].first * x + added[id].second == value);
        }
        auto inc = cht, dec = cht;
        auto inc_values = values_only, dec_values = values_only;
        auto check_id = [&](pair<ll, int> result, ll x) {
            auto [value, id] = result;
            assert(0 <= id && id < int(added.size()));
            assert(value == brute(x) && added[id].first * x + added[id].second == value);
        };
        for (ll x = -100; x <= 100; ++x) {
            assert(cht.query(x) == brute(x));
            assert(inc.query_increase(x) == brute(x));
            assert(dec.query_decrease(-x) == brute(-x));
            assert(inc_values.query_increase(x) == brute(x));
            assert(dec_values.query_decrease(-x) == brute(-x));
            check_id(cht.query_with_id(x), x);
            check_id(inc.query_increase_with_id(x), x);
            check_id(dec.query_decrease_with_id(-x), -x);
        }
    }
}

template<bool get_max>
inline void check_boundaries() {
    constexpr ll limit = 1LL << 62;
    for (bool reverse_order : {false, true}) {
        vector<pair<ll, ll>> lines{{limit, limit}, {limit - 1, -limit}, {-limit, limit}};
        if (reverse_order) reverse(lines.begin(), lines.end());
        MonotonicCHT<ll, get_max> cht;
        for (auto [a, b] : lines) cht.add_line(a, b);
        auto inc = cht, dec = cht;
        ll expected = get_max ? limit : -limit;
        assert(cht.query(0) == expected);
        assert(inc.query_increase(0) == expected);
        assert(dec.query_decrease(0) == expected);
    }
}

template<bool get_max>
inline void check_ties_and_interleaved() {
    for (bool reverse_order : {false, true}) {
        vector<pair<ll, ll>> lines{{-2, 0}, {-2, -1}, {-2, 1}, {-1, 0}, {0, 0}, {0, 0}, {1, 0}, {2, 0}};
        if (reverse_order) reverse(lines.begin(), lines.end());
        for (int direction : {-1, 0, 1}) {
            MonotonicCHT<ll, get_max> cht;
            for (int i = 0; i < int(lines.size()); ++i) {
                auto [a, b] = lines[i];
                cht.add_line(a, b, 7 * i + 11);
                ll x = direction * (i - 4);
                auto [value, id] = direction == 0 ? cht.query_with_id(x) : direction == 1 ? cht.query_increase_with_id(x) : cht.query_decrease_with_id(x);
                assert(id % 7 == 4);
                id = (id - 11) / 7;
                assert(0 <= id && id <= i);
                assert(lines[id].first * x + lines[id].second == value);
                for (int j = 0; j <= i; ++j) {
                    ll candidate = lines[j].first * x + lines[j].second;
                    assert(get_max ? candidate <= value : candidate >= value);
                }
            }
        }
    }
}

inline void check_clear_and_reuse() {
    MonotonicCHT<ll, false> cht;
    const auto &view = cht;
    assert(view.empty() && view.size() == 0);

    cht.add_line(0, 0, 0);
    assert(!view.empty() && view.size() == 1);
    cht.add_line(1, 0, 1);
    cht.add_line(2, 0, 2);
    assert(view.size() == 2);
    ll best = cht.query_increase(1);
    assert(best == 0 && view.size() == 1);

    cht.clear();
    assert(view.empty() && view.size() == 0);
    cht.add_line(-1, 10, 3);
    cht.add_line(-2, 12, 14);
    assert(!view.empty() && view.size() == 2);
    assert((cht.query_with_id(4) == pair<ll, int>{4, 14}));
}

template<class T, bool get_max>
inline void check_blocks() {
    for (bool rev : {false, true}) {
        MonotonicCHT<T, get_max> cht;
        vector<pair<T, T>> added;
        auto verify = [&](pair<T, int> ans, T x) {
            auto [y, i] = ans;
            assert(0 <= i && i < int(added.size()));
            assert(added[i].first * x + added[i].second == y);
            for (auto [a, b] : added) {
                T u = a * x + b;
                assert(get_max ? y >= u : y <= u);
            }
        };
        for (int i = 0; i < 1025; ++i) {
            T a = (i - 512) * (rev ? 1 : -1);
            T b = (get_max ? -1 : 1) * a * a;
            int id = cht.add_line(a, b);
            assert(id == i);
            added.emplace_back(a, b);
            verify(cht.query_with_id(i - 512), i - 512);
        }
        assert(cht.size() == added.size());
        auto inc = cht, dec = cht;
        for (int x = -1100; x <= 1100; ++x) {
            verify(cht.query_with_id(x), x);
            verify(inc.query_increase_with_id(x), x);
            verify(dec.query_decrease_with_id(-x), -x);
        }
        assert(inc.size() == 1 && dec.size() == 1 && cht.size() == added.size());
        cht.clear();
        added.clear();
        for (int i = 0; i < 1700; ++i) {
            int a = (get_max ? 1 : -1) * (rev ? -i : i);
            int b = (get_max ? -1 : 1) * i * i;
            int x = (rev ? -1 : 1) * (2 * i - 540);
            int id = cht.add_line(a, b);
            assert(id == i);
            added.emplace_back(a, b);
            verify(rev ? cht.query_decrease_with_id(x) : cht.query_increase_with_id(x), x);
            verify(cht.query_with_id(x), x);
        }
    }
}

inline void check_extreme_values() {
    constexpr ll h = 1LL << 62;
    MonotonicCHT<ll> low;
    MonotonicCHT<ll, true> high;
    low.add_line(h, -h);
    high.add_line(-h, 0);
    assert(low.query(2) == h && high.query(2) == LLONG_MIN);
    for (int count : {32, 64, 128, 256, 384, 512}) {
        for (int dir : {-1, 1}) {
            for (ll d : {0, 1, 2}) {
                low.clear();
                high.clear();
                for (int i = count - 1; i >= 0; --i) {
                    low.add_line(dir * i, i * i - h);
                    high.add_line(-dir * i, h - i * i);
                }
                low.add_line(-dir, h - d);
                high.add_line(dir, d - h);
                ll x = dir == 1 ? LLONG_MAX : LLONG_MIN;
                ll expected = min(-h, dir == 1 ? h - d - x : x + h - d);
                assert(low.query(x) == expected && high.query(x) == -expected);
                assert(low.query_increase(x) == expected);
                assert(high.query_decrease(x) == -expected);
            }
        }
    }
    MonotonicCHT<unsigned long long> u;
    for (unsigned i = 0; i < 1025; ++i) u.add_line(i, (1024 - i) * (1024 - i));
    assert(u.query(ULLONG_MAX) == 1024 * 1024);
    assert(u.query_increase(ULLONG_MAX) == 1024 * 1024);
}

int main() {
    check_extreme_values();
    check_blocks<ll, false>();
    check_blocks<ll, true>();
    check_blocks<int, false>();
    check_blocks<double, true>();
    check_clear_and_reuse();
    check_products();
    check_queries<false>();
    check_queries<true>();
    check_boundaries<false>();
    check_boundaries<true>();
    check_ties_and_interleaved<false>();
    check_ties_and_interleaved<true>();
    MonotonicCHT<double, false> floating;
    floating.add_line(0.5, 1.25, 42);
    floating.add_line(1.5, 0.25, 100);
    auto [value, id] = floating.query_with_id(2.0);
    assert(value == 2.25 && id == 42);
    MonotonicCHT<ll, true> default_id;
    default_id.add_line(1, 0);
    assert((default_id.query_with_id(2) == pair<ll, int>{2, 0}));
}
