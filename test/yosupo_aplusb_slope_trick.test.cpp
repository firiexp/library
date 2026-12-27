#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/cht/slope_trick.cpp"

template<class T>
inline void verify(const SlopeTrick<T> &st, T x) {
    constexpr bool small = is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8;
#ifdef __SIZEOF_INT128__
    using Wide = conditional_t<small, __int128, long double>;
#else
    using Wide = conditional_t<small, long long, long double>;
#endif
    Wide expected = st.min_f;
    auto l = st.L;
    auto r = st.R;
    while (!l.empty()) {
        expected += max<Wide>(0, Wide(l.top()) + st.add_l - x);
        l.pop();
    }
    while (!r.empty()) {
        expected += max<Wide>(0, Wide(x) - (Wide(r.top()) + st.add_r));
        r.pop();
    }
    T actual = st.eval(x);
    if constexpr (small) assert(actual == expected);
    else assert(abs(actual - expected) <= 1e-9L);
}

template<class T>
inline void verify_add_abs(SlopeTrick<T> &st, T a) {
    verify(st, a);
    auto reference = st;
    reference.add_a_minus_x(a);
    reference.add_x_minus_a(a);
    st.add_abs(a);
    assert(!st.eval_cache_valid);
    auto actual = st.query(), expected = reference.query();
    assert(actual.lx == expected.lx && actual.rx == expected.rx && actual.min_f == expected.min_f);
    assert(st.L.size() == reference.L.size() && st.R.size() == reference.R.size());
    for (int dx : {-20, -1, 0, 1, 20}) {
        T x = a + T(dx);
        assert(st.eval(x) == reference.eval(x));
        verify(st, x);
    }
}

template<class T>
inline void abs_check() {
    for (int mode = 0; mode < 8; ++mode) {
        SlopeTrick<T> st;
        if (mode != 0) {
            st.add_a_minus_x(T(-4));
            st.add_x_minus_a(T(7));
        }
        if (mode == 2) st.clear_left();
        if (mode == 3) st.clear_right();
        if (mode == 4) st.shift(T(-8), T(12));
        if (mode == 5) {
            SlopeTrick<T> other;
            other.add_a_minus_x(T(-10));
            other.add_x_minus_a(T(13));
            other.shift(T(-2), T(3));
            verify(other, T(0));
            st.merge(other);
        }
        if (mode == 6) st.clear_left(), st.clear_right();
        if (mode == 7) st.shift(T(-1000000), T(1000000));
        st.add_all(T(-17));
        for (T a : {T(0), T(-30), T(30), T(-4), T(7), T(7), T(0.5)}) verify_add_abs(st, a);
    }
}

template<class T>
inline void random_check() {
    mt19937 rng(117);
    for (int tc = 0; tc < 1000; ++tc) {
        SlopeTrick<T> st;
        verify(st, T(0));
        for (int step = 0; step < 200; ++step) {
            T a = T((int(rng() % 101) - 50) * 0.5);
            switch (rng() % 10) {
                case 0: verify_add_abs(st, a); break;
                case 1: st.add_a_minus_x(a); break;
                case 2: st.add_x_minus_a(a); break;
                case 3: st.add_all(a); break;
                case 4: st.shift(a); break;
                case 5: st.shift(a, a + int(rng() % 11)); break;
                case 6: st.clear_left(); break;
                case 7: st.clear_right(); break;
                case 8: {
                    SlopeTrick<T> other;
                    for (int i = 0; i < 8; ++i) other.add_abs(T(int(rng() % 101) - 50));
                    other.shift(-3, 7);
                    verify(other, a);
                    st.merge(other);
                    verify(other, a);
                    break;
                }
                default: break;
            }
            for (int i = 0; i < 5; ++i) verify(st, T(int(rng() % 1001) - 500));
        }
    }
}

inline void cache_check() {
    SlopeTrick<long long> st;
    st.add_abs(-4);
    st.add_abs(7);
    for (unsigned i = 0; i <= st.direct_limit; ++i) verify(st, 0LL);
    assert(st.eval_cache_valid);
    auto l = st.eval_l, r = st.eval_r;
    for (int i = 0; i < 100; ++i) {
        st.shift(-1, 2);
        st.add_all(-3);
        assert(st.eval_cache_valid);
        verify(st, (long long)i);
        assert(st.eval_l == l && st.eval_r == r);
    }
    SlopeTrick<long long> many;
    for (int i = 0; i < 4096; ++i) many.add_abs(i);
    for (int i = 0; i < 5; ++i) {
        many.add_abs(i);
        for (int j = 0; j < 4; ++j) verify(many, 6000LL + j);
        assert(many.eval_cache_valid == (i == 0));
    }
    for (unsigned i = 0; i <= many.direct_limit; ++i) verify(many, -6000LL);
    assert(many.eval_cache_valid);
    SlopeTrick<double> real_st;
    real_st.add_abs(0.25);
    for (unsigned i = 0; i <= real_st.direct_limit; ++i) verify(real_st, 0.5);
    assert(real_st.eval_cache_valid);
    real_st.shift(-0.5, 1.25);
    assert(!real_st.eval_cache_valid);
    verify(real_st, 0.75);
    for (long long offset : {-9000000000000000000LL, 9000000000000000000LL}) {
        for (int n = 1; n <= 4; ++n) {
            SlopeTrick<long long> huge;
            huge.shift(offset);
            for (int i = 0; i < n; ++i) verify_add_abs(huge, 0LL);
            verify(huge, 0LL);
            verify(huge, -1000000000000000000LL);
            verify(huge, 1000000000000000000LL);
            huge.shift(-1, 1);
            verify(huge, 0LL);
            verify(huge, -1000000000000000000LL);
            verify(huge, 1000000000000000000LL);
        }
    }
}

template<class Q>
inline auto heap_values(Q q) {
    vector<decay_t<decltype(q.top())>> values;
    while (!q.empty()) {
        values.push_back(q.top());
        q.pop();
    }
    return values;
}

template<class T>
inline void insertion_check() {
    using S = SlopeTrick<T>;
    auto check = [](const S &st) {
        for (int x = -19; x <= 19; x += 2) verify(st, T(x));
        assert(st.eval_cache_valid);
        auto sorted = [](vector<T> v, T offset) {
            if constexpr (!S::raw_eval_cache) for (T &a : v) a += offset;
            sort(v.begin(), v.end());
            return v;
        };
        assert(st.eval_l == sorted(st.L.values(), st.add_l));
        assert(st.eval_r == sorted(st.R.values(), st.add_r));
    };
    S st;
    st.shift(T(-4), T(5));
    check(st);
    mt19937 rng(57138);
    for (int i = 0; i < 192; ++i) {
        T a = T(int(rng() % 97) - 48) / T(4);
        if (i % 3 == 0) st.add_a_minus_x(a);
        if (i % 3 == 1) st.add_x_minus_a(a);
        if (i % 3 == 2) st.add_abs(a);
        if (i % 16 == 0) {
            auto copy = st;
            copy.L.push(T(-40) - copy.add_l);
            copy.R.push(T(40) - copy.add_r);
            copy.eval_cache_valid = false;
            check(copy);
            copy = st;
            copy.add_abs(-a);
            check(copy);
            copy = st;
            copy.shift(T(-1), T(2));
            check(copy);
            copy = st;
            copy.clear_left();
            check(copy);
            swap(st, copy);
            check(copy);
            swap(st, copy);
        }
        st.add_all(T(-2));
        check(st);
    }
}

template<class T>
inline void cache_rebuild_check() {
    SlopeTrick<T> st;
    static_assert(is_same_v<decltype(st.L.values()), const vector<T> &>);
    static_assert(is_same_v<decltype(st.R.values()), const vector<T> &>);
    for (int step = 0; step < 20; ++step) {
        for (int i = 0; i < 32; ++i) st.add_abs(T(i % 9 - 4) / T(2));
        st.shift(T(-0.5), T(1.5));
        auto l = heap_values(st.L), r = heap_values(st.R);
        for (int x = -32; x <= 32; ++x) verify(st, T(x));
        assert(heap_values(st.L) == l && heap_values(st.R) == r);
        assert(st.eval_cache_valid);
        assert(st.eval_l.size() == st.L.size() && st.eval_r.size() == st.R.size());
        st.L.push(T(-100) - st.add_l);
        st.R.push(T(100) - st.add_r);
        st.eval_cache_valid = false;
        verify(st, T(-200));
        verify(st, T(200));
        st.clear_left();
        for (unsigned i = 0; i <= st.direct_limit; ++i) verify(st, T(-10));
        assert(st.eval_l.empty());
        st.clear_right();
        for (unsigned i = 0; i <= st.direct_limit; ++i) verify(st, T(10));
        assert(st.eval_r.empty());
    }
}

inline void large_hinge_check() {
    using T = long long;
    const T inf = SlopeTrick<T>::INF;
    mt19937 rng(301);
    for (T center : {-inf - 1, -inf, -inf + 1, T(0), inf - 1, inf, inf + 1}) {
        for (bool left : {false, true}) {
            SlopeTrick<T> st;
            if (left) st.add_a_minus_x(center);
            else st.add_x_minus_a(center);
            assert(st.query().min_f == 0);
            assert(st.eval(center) == 0);
        }
        for (int mode = 0; mode < 4; ++mode) {
            SlopeTrick<T> st;
            vector<pair<T, bool>> hinges;
            if (mode != 0) {
                st.add_abs(center);
                st.eval(center);
                if (mode == 1) {
                    st.clear_left();
                    hinges.emplace_back(center, false);
                } else if (mode == 2) {
                    st.clear_right();
                    hinges.emplace_back(center, true);
                } else {
                    st.clear_left();
                    st.clear_right();
                }
            }
            for (int step = 0; step < 20; ++step) {
                T shift = T(rng() % 21) - 10;
                st.shift(shift);
                for (auto &h : hinges) h.first += shift;
                T a = center + T(rng() % 21) - 10;
                bool left = rng() % 2;
                if (left) st.add_a_minus_x(a);
                else st.add_x_minus_a(a);
                hinges.emplace_back(a, left);
                T minimum = numeric_limits<T>::max();
                for (T x = center - 250; x <= center + 250; ++x) {
                    T expected = 0;
                    for (auto [point, is_left] : hinges) {
                        expected += max<T>(0, is_left ? point - x : x - point);
                    }
                    assert(st.eval(x) == expected);
                    minimum = min(minimum, T(expected));
                }
                assert(st.query().min_f == minimum);
            }
        }
    }
}

template<class T>
inline void grid_check() {
    mt19937 gen(838);
    using S = SlopeTrick<T>;
    auto scaled = [](int x) { return is_floating_point_v<T> ? T(x) / 2 : T(x); };
    constexpr int n = 200;
    for (int trial = 0; trial < 120; ++trial) {
        S st;
        vector<int> f(2 * n + 1);
        for (int step = 0; step < 48; ++step) {
            int op = int(gen() % 10), a = int(gen() % 51) - 25;
            if (op <= 3) {
                if (op == 0) st.add_a_minus_x(scaled(a));
                if (op == 1) st.add_x_minus_a(scaled(a));
                if (op == 2) st.add_abs(scaled(a));
                if (op == 3) st.add_all(scaled(a));
                for (int x = -n; x <= n; ++x) {
                    if (op == 0) f[x + n] += max(0, a - x);
                    if (op == 1) f[x + n] += max(0, x - a);
                    if (op == 2) f[x + n] += abs(x - a);
                    if (op == 3) f[x + n] += a;
                }
            } else if (op == 4) {
                st.clear_right();
                for (int i = 1; i <= 2 * n; ++i) f[i] = min(f[i], f[i - 1]);
            } else if (op == 5) {
                st.clear_left();
                for (int i = 2 * n; i > 0; --i) f[i - 1] = min(f[i - 1], f[i]);
            } else if (op <= 7) {
                int l = int(gen() % 7) - 3, r = int(gen() % 7) - 3;
                if (op == 6) r = l;
                if (l > r) swap(l, r);
                if (op == 6) st.shift(scaled(l));
                else st.shift(scaled(l), scaled(r));
                auto prev = f;
                auto value = [&](int i) {
                    if (i < 0) return prev[0] + i * (prev[1] - prev[0]);
                    if (i > 2 * n) return prev[2 * n] + (i - 2 * n) * (prev[2 * n] - prev[2 * n - 1]);
                    return prev[i];
                };
                for (int i = 0; i <= 2 * n; ++i) {
                    f[i] = value(i - l);
                    for (int j = l + 1; j <= r; ++j) f[i] = min(f[i], value(i - j));
                }
            } else {
                S other;
                other.add_all(scaled(a));
                other.add_abs(scaled(a));
                other.shift(scaled(-2), scaled(3));
                for (int x = -n; x <= n; ++x) f[x + n] += a + max({0, a - 2 - x, x - a - 3});
                if (op == 8) st.merge(other);
                else {
                    other.merge(st);
                    swap(st, other);
                }
                assert(other.eval(scaled(a)) == 0 && other.query().min_f == 0);
                assert(other.L.empty() && other.R.empty());
            }
            int low = int(min_element(f.begin(), f.end()) - f.begin());
            int high = 2 * n - int(min_element(f.rbegin(), f.rend()) - f.rbegin());
            auto q = st.query();
            assert(q.min_f == scaled(f[low]));
            assert(q.lx == (low == 0 ? -S::INF : scaled(low - n)));
            assert(q.rx == (high == 2 * n ? S::INF : scaled(high - n)));
            if (step % 4 == 0) {
                for (int x = -n; x <= n; x += 9) {
                    T actual = st.eval(scaled(x));
                    assert(actual == scaled(f[x + n]));
                }
                assert(st.eval_cache_valid);
            }
            for (int x : {-n, n, a, -a, 0}) assert(st.eval(scaled(x)) == scaled(f[x + n]));
        }
    }
}

template<class T>
inline void extreme_int_check() {
    T lo = numeric_limits<T>::min(), hi = numeric_limits<T>::max();
    SlopeTrick<T> st;
    st.add_all(lo);
    st.add_a_minus_x(hi);
    for (int i = 0; i < 40; ++i) {
        assert(st.eval(0) == -1);
        assert(st.eval(lo) == hi);
        assert(st.eval(hi) == lo);
    }
    assert(st.eval_cache_valid);
    st.add_x_minus_a(lo);
    assert(st.query().min_f == hi && st.eval(0) == hi);
    SlopeTrick<T> tall;
    tall.add_a_minus_x(lo);
    tall.add_a_minus_x(hi);
    tall.add_a_minus_x(hi);
    for (int i = 0; i < 40; ++i) {
        assert(tall.eval(hi) == 0);
        assert(tall.eval(hi - 1) == 2);
    }
}

template<class T>
inline void extreme_real_check() {
    T hi = numeric_limits<T>::max();
    SlopeTrick<T> s;
    s.add_all(-hi);
    s.add_a_minus_x(hi);
    s.add_a_minus_x(-hi);
    for (int i = 0; i < 40; ++i) {
        assert(s.eval(hi) == -hi);
        assert(s.eval(0) == 0);
        assert(s.eval(-hi) == hi);
    }
    s.add_x_minus_a(-hi);
    assert(s.query().min_f == hi && s.eval(0) == hi);
    SlopeTrick<T> t;
    t.add_all(-hi);
    t.add_x_minus_a(-hi);
    for (int i = 0; i < 40; ++i) {
        assert(t.eval(0) == 0);
        assert(t.eval(hi) == hi);
    }
    t.add_a_minus_x(hi);
    assert(t.query().min_f == hi && t.eval(0) == hi);
}

inline void extreme_check() {
    static_assert(!SlopeTrick<bool>::raw_eval_cache);
    extreme_int_check<signed char>();
    extreme_int_check<short>();
    extreme_int_check<int>();
    extreme_int_check<long long>();
    extreme_real_check<float>();
    extreme_real_check<double>();
    extreme_real_check<long double>();
    SlopeTrick<double> real;
    double x = numeric_limits<double>::max() / 2;
    double l = nextafter(x, 0.0), r = nextafter(x, numeric_limits<double>::max());
    for (int i = 0; i < 32; ++i) real.add_abs(x);
    for (int i = 0; i < 3; ++i) {
        assert(real.eval(x) == 0);
        assert(real.eval(l) == 32 * (x - l));
        assert(real.eval(r) == 32 * (r - x));
    }
#ifdef __SIZEOF_INT128__
    extreme_int_check<__int128>();
    static_assert(!SlopeTrick<__int128>::raw_eval_cache);
    SlopeTrick<__int128> wide;
    __int128 shift = __int128(1) << 107;
    wide.shift(shift);
    wide.add_abs(shift + 1);
    wide.add_abs(shift - 2);
    for (int i = 0; i < 40; ++i) assert(wide.eval(shift - 10) == 19);
    wide.shift(-shift);
    assert(wide.eval(0) == 3);
#endif
}

int main() {
    grid_check<long long>();
    grid_check<int>();
    grid_check<double>();
    extreme_check();
    large_hinge_check();
    abs_check<long long>();
    abs_check<int>();
    abs_check<double>();
    random_check<long long>();
    random_check<int>();
    random_check<double>();
    cache_check();
    insertion_check<long long>();
    insertion_check<double>();
    cache_rebuild_check<long long>();
    cache_rebuild_check<double>();
}
