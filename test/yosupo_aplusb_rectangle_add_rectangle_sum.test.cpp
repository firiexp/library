#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/range_query_2d/rectangle_add_rectangle_sum.cpp"

using ll = long long;
using ull = unsigned long long;
#ifdef __SIZEOF_INT128__
using Wide = __int128;
inline constexpr ll k = 3000000000LL;
#else
using Wide = long long;
inline constexpr ll k = 30000;
#endif

struct Ring {
    int v;
    explicit Ring(ll n) : v(int((n % 1009 + 1009) % 1009)) {}
    Ring &operator+=(Ring y) {
        v += y.v;
        if (v >= 1009) v -= 1009;
        return *this;
    }
    Ring operator+(Ring y) const { return Ring(v + y.v); }
    Ring operator-(Ring y) const { return Ring(v - y.v); }
    Ring operator*(Ring y) const { return Ring(v * y.v); }
    bool operator==(Ring y) const { return v == y.v; }
};

template<class T, class C>
inline void grid_check(C offset) {
    mt19937 gen(945);
    for (int mode = 0; mode < 8; ++mode) {
        RectangleAddRectangleSum<T, C> ds;
        vector<vector<ll>> grid(17, vector<ll>(17));
        vector<T> expected;
        for (int i = 0; i < 1000; ++i) {
            int l = int(gen() % 18), d = int(gen() % 18);
            int r = int(gen() % 18), u = int(gen() % 18);
            if (l > r) swap(l, r);
            if (d > u) swap(d, u);
            bool query = gen() & 1;
            if (mode == 1) query = i >= 500;
            if (mode == 2) query = i < 500;
            if (mode == 3) query = i % 101 == 0;
            if (mode == 4) query = i % 101 != 0;
            if (mode == 5) query = (i / 64) & 1;
            if (mode == 6) l = d = 1, r = u = 16;
            if (mode == 7) query = i > 900;
            if (query) {
                ds.add_query(offset + l, offset + d, offset + r, offset + u);
                ll sum = 0;
                for (int x = l; x < r; ++x)
                    for (int y = d; y < u; ++y) sum += grid[x][y];
                expected.push_back(T(sum));
            } else {
                ll w = int(gen() % 23) - 11;
                ds.add_rectangle(offset + l, offset + d, offset + r, offset + u, T(w));
                for (int x = l; x < r; ++x)
                    for (int y = d; y < u; ++y) grid[x][y] += w;
            }
            if ((i & (i + 1)) == 0 || i == 64 || i == 512 || i == 999) {
                auto actual = ds.solve();
                assert(actual == expected);
                assert(ds.solve() == expected);
            }
        }
    }
}

template<class T>
inline void limit_check() {
    constexpr T lo = numeric_limits<T>::min(), hi = numeric_limits<T>::max();
    RectangleAddRectangleSum<T, T> st;
    assert(st.solve().empty());
    st.add_query(lo, lo, hi, hi);
    st.add_rectangle(lo, lo, hi, hi, lo);
    st.add_query(hi - 1, hi - 1, hi, hi);
    st.add_query(lo, lo, lo + 1, lo + 1);
    st.add_rectangle(lo, lo, hi, hi, hi);
    st.add_query(-1, -1, 1, 1);
    st.add_rectangle(lo, lo, hi, hi, 1);
    vector<T> ans{T(0), lo, lo, T(-4)};
    for (int i = 0; i < 400; ++i) {
        st.add_rectangle(lo, hi - 1, lo + 1, hi, i & 1 ? hi : lo);
        st.add_query(lo, lo, hi, hi);
        ans.push_back((i & 1) ? T(-1) : lo);
        st.add_query(lo + 1, lo, hi, hi);
        ans.push_back(T(0));
        if (i & 1) st.add_rectangle(lo, hi - 1, lo + 1, hi, 1);
    }
    assert(st.solve() == ans);
}

template<class T, class C>
inline void spread_check(C low, C high) {
    struct Update {
        C l, d, r, u;
        int w;
    };
    mt19937 rng(90121);
    for (int mode = 0; mode < 7; ++mode) {
        RectangleAddRectangleSum<T, C> ds;
        vector<Update> prior;
        vector<T> ans;
        for (int i = 0; i < 1500; ++i) {
            auto base = [&]() { return rng() & 1 ? high : low; };
            C x = base(), y = base();
            auto delta = [&]() { return int(rng() % 4097); };
            C l = x + delta(), r = x + delta(), d = y + delta(), u = y + delta();
            if (l > r) swap(l, r);
            if (d > u) swap(d, u);
            bool ask = rng() & 1;
            if (mode == 1) ask = i >= 500;
            if (mode == 2) ask = (i / 120) & 1;
            if (mode == 3) ask = i % 149 == 148;
            if (mode == 4) ask = i % 149 != 0;
            if (mode == 5) ask = i & 1;
            if (mode == 6) d = C(0), u = C(1 + i % 128);
            if (ask) {
                ds.add_query(l, d, r, u);
                ll sum = 0;
                for (auto &a : prior) {
                    C lx = max(l, a.l), rx = min(r, a.r);
                    C ly = max(d, a.d), ry = min(u, a.u);
                    if (lx < rx && ly < ry) sum += ll(rx - lx) * ll(ry - ly) * a.w;
                }
                ans.push_back(T(sum));
            } else {
                int weight = int(rng() % 31) - 15;
                ds.add_rectangle(l, d, r, u, T(weight));
                prior.push_back({l, d, r, u, weight});
            }
            if (i == 126 || i == 127 || i == 128 || i == 1023) assert(ds.solve() == ans);
        }
        assert(ds.solve() == ans);
    }
}

inline void single_cell_check() {
    RectangleAddRectangleSum<int, bool> ds;
    vector<int> ans;
    for (int x = 1; x <= 300; ++x) {
        ds.add_rectangle(false, false, true, true, 1);
        ds.add_query(false, false, true, true);
        ans.push_back(x);
    }
    assert(ds.solve() == ans);
}

int main() {
    single_cell_check();
    spread_check<ll, int>(numeric_limits<int>::min(), numeric_limits<int>::max() - 4096);
    spread_check<ll, ll>(numeric_limits<ll>::min(), numeric_limits<ll>::max() - 4096);
    spread_check<Ring, ll>(numeric_limits<ll>::min(), numeric_limits<ll>::max() - 4096);
    spread_check<ull, ull>(0, numeric_limits<ull>::max() - 4096);
    limit_check<int>();
    limit_check<ll>();
#ifdef __SIZEOF_INT128__
    spread_check<__int128, __int128>(-(__int128(1) << 119), __int128(1) << 119);
    limit_check<__int128>();
    grid_check<__int128, __int128>((__int128(1) << 118) - 40);
#endif
    grid_check<ll, int>(-9);
    grid_check<int, ll>(numeric_limits<ll>::min());
    grid_check<ll, ull>(numeric_limits<ull>::max() - 17);
    grid_check<Ring, int>(-995);
    grid_check<ull, int>(-9);
    grid_check<double, int>(-9);
    grid_check<float, ll>(numeric_limits<ll>::min());
    grid_check<double, ull>(numeric_limits<ull>::max() - 17);
    grid_check<long double, ll>(1LL << 60);
#ifdef __SIZEOF_INT128__
    grid_check<double, __int128>(-(__int128(1) << 112));
#endif
    RectangleAddRectangleSum<double, ll> shifted;
    ll offset = 1LL << 60;
    for (int i = 0; i < 400; ++i) {
        shifted.add_rectangle(offset + i, -offset - i, offset + i + 1, -offset + 1, 0.125);
        shifted.add_query(offset + i, -offset - i, offset + i + 1, -offset - i + 1);
        if (i == 0 || i == 63 || i == 64 || i == 399)
            assert(shifted.solve() == vector<double>(i + 1, 0.125));
    }
    for (int n : {32, 33, 100, 512, 513}) {
        for (int width : {2047, 2048, 2051, 2052}) {
            RectangleAddRectangleSum<float, ll> ds;
            for (int i = 0; i < n; ++i)
                ds.add_rectangle(offset, i, offset + width, i + 1, 0.25f);
            for (int i = 0; i < n; ++i)
                ds.add_query(offset + i, 0, offset + width, n);
            auto ans = ds.solve();
            for (int i = 0; i < n; ++i) assert(ans[i] == (width - i) * n * 0.25f);
        }
    }
    RectangleAddRectangleSum<long long> basic;
    basic.add_rectangle(0, 0, 2, 2, 2);
    basic.add_query(0, 0, 2, 2);
    basic.add_rectangle(0, 0, 2, 2, 3);
    basic.add_query(0, 0, 2, 2);
    basic.add_query(2, 0, 3, 2);
    basic.add_query(0, 2, 2, 3);
    basic.add_rectangle(1, 0, 1, 2, -7);
    basic.add_query(0, 0, 2, 0);
    basic.add_query(1, 1, 2, 2);
    assert((basic.solve() == vector<ll>{8, 20, 0, 0, 0, 5}));

    RectangleAddRectangleSum<Wide, ll> large;
    large.add_query(-k, -k, k, k);
    large.add_rectangle(-k, -k, k, k, -7);
    large.add_query(-k, -k, k, k);
    large.add_query(k - 1, k - 1, k, k);
    assert((large.solve() == vector<Wide>{0, -Wide(28) * k * k, -7}));
    ll low = numeric_limits<ll>::min();
    large.add_rectangle(low, 0, low + 1, 1, 1);
    large.add_query(low, 0, low + 1, 1);
    assert(large.solve().back() == 1);

    struct Update {
        ll l, d, r, u, w;
    };
    mt19937 rng(796);
    auto coord = [&]() -> ll { return (int(rng() % 3) - 1) * k + int(rng() % 9) - 4; };
    for (int t = 0; t < 1000; ++t) {
        RectangleAddRectangleSum<Wide, ll> ds;
        vector<Update> updates;
        vector<Wide> expected;
        for (int i = 0; i < 100; ++i) {
            ll l = coord(), d = coord(), r = coord(), u = coord();
            if (l > r) swap(l, r);
            if (d > u) swap(d, u);
            if (rng() & 1) {
                ll w = int(rng() % 21) - 10;
                updates.push_back({l, d, r, u, w});
                ds.add_rectangle(l, d, r, u, w);
            } else {
                ds.add_query(l, d, r, u);
                Wide sum = 0;
                for (auto a : updates) {
                    ll dx = max(0LL, min(a.r, r) - max(a.l, l));
                    ll dy = max(0LL, min(a.u, u) - max(a.d, d));
                    sum += Wide(dx) * dy * a.w;
                }
                expected.push_back(sum);
            }
        }
        assert(ds.solve() == expected);
    }
}
