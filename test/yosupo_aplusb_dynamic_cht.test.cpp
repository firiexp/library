#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
template<class T> constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;

#include "../datastructure/cht/dynamic_cht.cpp"

template<class T>
void check_prefixes(const vector<pair<T, T>> &lines, const vector<T> &xs) {
    using Value = conditional_t<is_integral_v<T>, __int128, T>;
    DynamicCHT<T, false> lower;
    DynamicCHT<T, true> upper;
    constexpr Value inf = numeric_limits<Value>::has_infinity ?
                          numeric_limits<Value>::infinity() : numeric_limits<Value>::max();
    vector<Value> minima(xs.size(), inf), maxima(xs.size(), -inf);
    int count = 0;
    for (auto [a, b] : lines) {
        ++count;
        lower.add_line(a, b);
        upper.add_line(a, b);
        for (size_t i = 0; i < xs.size(); ++i) {
            Value y;
            if constexpr (is_integral_v<T>) y = Value(a) * xs[i] + b;
            else y = fma(a, xs[i], b);
            minima[i] = min(minima[i], y);
            maxima[i] = max(maxima[i], y);
            if constexpr (is_integral_v<T>) {
                auto check = [&](pair<T, int> result, Value value) {
                    auto [answer, id] = result;
                    assert(0 <= id && id < count);
                    auto [slope, intercept] = lines[id];
                    assert(Value(slope) * xs[i] + intercept == value);
                    if (numeric_limits<T>::min() <= value && value <= numeric_limits<T>::max()) {
                        assert(answer == value);
                    }
                };
                check(lower.query_with_id(xs[i]), minima[i]);
                check(upper.query_with_id(xs[i]), maxima[i]);
            } else {
                assert(lower.query(xs[i]) == minima[i]);
                assert(upper.query(xs[i]) == maxima[i]);
            }
        }
    }
}

void check_integer() {
    using ll = long long;
    constexpr ll lo = LLONG_MIN, hi = LLONG_MAX;
    vector<ll> xs{hi, -1, lo, 0, 1, hi - 1, lo + 1, 3, -3, 2, -2};
    check_prefixes<ll>({{0, hi}, {0, lo}, {0, lo}, {0, hi}, {1, lo}, {-1, hi}}, xs);
    check_prefixes<ll>({{1, hi}, {0, lo}, {0, hi}, {-1, lo}, {1, lo}}, xs);
    check_prefixes<ll>({{hi, lo}, {lo, hi}, {hi - 1, hi}, {lo + 1, lo}, {0, 0}}, xs);
    check_prefixes<ll>({{hi, -hi}, {0, 3}, {2, 0}, {-2, -3}, {0, -3}, {-2, 3}}, xs);
    check_prefixes<ll>({{0, -1}, {1, hi - 1}, {-1, hi - 1}, {0, lo}, {1, lo}, {-1, lo}}, xs);
    check_prefixes<ll>({{0, hi}, {1, lo}, {-1, lo}, {0, lo}, {1, hi}, {-1, hi}}, xs);
    DynamicCHT<ll> cht;
    cht.add_line(0, 0, 17);
    cht.add_line(1, hi);
    cht.add_line(-1, hi);
    cht.add_line(0, 1);
    cht.add_line(0, lo);
    assert(cht.query_with_id(lo) == make_pair(lo, 4));
    assert(cht.query_with_id(hi) == make_pair(lo, 4));
    mt19937_64 rng(561);
    for (int rep = 0; rep < 100; ++rep) {
        vector<pair<ll, ll>> lines;
        for (int i = 0; i < 50; ++i) {
            auto draw = [&] { return xs[rng() % xs.size()]; };
            lines.emplace_back(draw(), draw());
        }
        check_prefixes(lines, xs);
    }
    for (int rep = 0; rep < 80; ++rep) {
        vector<pair<ll, ll>> lines;
        for (int i = 0; i < 60; ++i) {
            lines.emplace_back(ll(rng() % 41) - 20, ll(rng() % 801) - 400);
        }
        shuffle(xs.begin(), xs.end(), rng);
        check_prefixes(lines, xs);
    }
    vector<pair<ll, ll>> tangents;
    for (ll i = -40; i <= 40; ++i) {
        tangents.emplace_back(2 * i, -i * i);
        xs.push_back(i);
    }
    shuffle(tangents.begin(), tangents.end(), rng);
    tangents.emplace_back(0, 10000);
    check_prefixes(tangents, xs);
}

template<class T>
void check_floating() {
    const T big = numeric_limits<T>::max(), tiny = numeric_limits<T>::denorm_min();
    vector<T> xs{big, tiny, -big, -tiny, 0, T(1.5), T(-1.5)};
    for (T x : {T(1), T(-1), T(1) / 3, T(-1) / 3}) {
        xs.push_back(nextafter(x, big));
        xs.push_back(nextafter(x, -big));
        xs.push_back(x);
    }
    check_prefixes<T>({{0, 0}, {3, 1}, {3, -1}, {-3, 1}, {-3, 1}, {-3, -1}}, xs);
    check_prefixes<T>({{big, -big}, {-big, big}, {0, tiny}, {0, -tiny}}, xs);
    check_prefixes<T>({{-big, -big}, {big, big}, {0, 0}}, xs);
    check_prefixes<T>({{tiny, big}, {-tiny, -big}, {big, tiny}, {-big, -tiny}}, xs);
    check_prefixes<T>({{0, -tiny}, {big, 0}, {-big, tiny}, {0, tiny}}, xs);
    mt19937_64 rng(561);
    uniform_real_distribution<T> value(-10, 10);
    for (int rep = 0; rep < 80; ++rep) {
        vector<pair<T, T>> lines;
        vector<T> queries;
        for (int i = 0; i < 50; ++i) {
            T a = value(rng), b = value(rng);
            lines.emplace_back(a, b);
            queries.push_back(value(rng));
            if (i > 0) {
                auto [c, d] = lines[i - 1];
                T x = (d - b) / (a - c);
                if (isfinite(x)) {
                    queries.push_back(x);
                    queries.push_back(nextafter(x, big));
                    queries.push_back(nextafter(x, -big));
                }
            }
        }
        shuffle(queries.begin(), queries.end(), rng);
        check_prefixes(lines, queries);
    }
    uniform_int_distribution<int> exponent(numeric_limits<T>::min_exponent - numeric_limits<T>::digits,
                                           numeric_limits<T>::max_exponent - 1);
    auto scaled = [&] { return scalbn(value(rng) / 8, exponent(rng)); };
    for (int rep = 0; rep < 40; ++rep) {
        vector<pair<T, T>> lines;
        vector<T> queries = xs;
        for (int i = 0; i < 40; ++i) {
            lines.emplace_back(scaled(), scaled());
            queries.push_back(scaled());
        }
        check_prefixes(lines, queries);
    }
}

int main() {
    check_integer();
    check_floating<double>();
    check_floating<long double>();
}
