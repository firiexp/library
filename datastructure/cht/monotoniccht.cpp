#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_CHT_MONOTONICCHT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_CHT_MONOTONICCHT_CPP

template<class T, bool get_max = false>
class MonotonicCHT {
    struct P {
        T first, second;
        int id = -1;
    };

    using U = unsigned long long;
    static constexpr unsigned width = 128;
    static_assert(!numeric_limits<T>::is_integer || sizeof(T) <= 8);

    vector<vector<P>> rows;
    vector<conditional_t<is_integral_v<T>, T, pair<P, P>>> borders;

    static T cutoff(const P &a, const P &b) {
        if (a.first < b.first) return cutoff(b, a);
        U d = U(a.first) - U(b.first);
        if (a.second < b.second) {
            U k = (U(b.second) - U(a.second) - 1) / d + 1;
            return T(min(k, U(numeric_limits<T>::max())));
        }
        U k = (U(a.second) - U(b.second)) / d;
        if (k >= -U(numeric_limits<T>::lowest())) return numeric_limits<T>::lowest();
        return -T(k);
    }

    const P &line(unsigned i) const { return rows[i / width][i % width]; }
    P &line(unsigned i) { return rows[i / width][i % width]; }

    void update_border(unsigned i) {
        const auto &a = rows[i - 1].back(), &b = rows[i].front();
        if constexpr (is_integral_v<T>) borders[i - 1] = cutoff(a, b);
        else borders[i - 1] = {a, b};
    }

    int next_id = 0;
    unsigned first = 0, last = 0;
    bool reverse_order = false;

#ifndef __SIZEOF_INT128__
    static pair<U, U> product(T a, T b, T c, T d) {
        U x = a < b ? U(b) - U(a) : U(a) - U(b);
        U y = c < d ? U(d) - U(c) : U(c) - U(d);
        U x0 = x & 0xffffffff, x1 = x >> 32, y0 = y & 0xffffffff, y1 = y >> 32;
        U mid = (x0 * y0 >> 32) + x0 * y1;
        U hi = x1 * y1 + (mid >> 32) + (((mid & 0xffffffff) + x1 * y0) >> 32);
        U lo = x * y;
        if ((a < b) != (c < d)) {
            lo = -lo;
            hi = -hi - (lo != 0);
        }
        return {hi ^ (U(1) << 63), lo};
    }
#endif

public:
    bool empty() const { return first == last; }
    size_t size() const { return last - first; }
    void clear() {
        next_id = first = last = 0;
    }

    static bool check(const P &l1, const P &l2, const P &l3) {
        if constexpr (is_integral_v<T>) {
#ifdef __SIZEOF_INT128__
            return (__int128(l2.second) - l1.second) * (__int128(l2.first) - l3.first)
                >= (__int128(l3.second) - l2.second) * (__int128(l1.first) - l2.first);
#else
            return product(l2.second, l1.second, l2.first, l3.first)
                >= product(l3.second, l2.second, l1.first, l2.first);
#endif
        } else {
            return ((static_cast<long double>(l2.second) - l1.second) * (static_cast<long double>(l2.first) - l3.first)
                 >= (static_cast<long double>(l3.second) - l2.second) * (static_cast<long double>(l1.first) - l2.first));
        }
    }

    int add_line(T a, T b, int id = -1) {
#if defined(LOCAL) && !defined(NDEBUG)
        if constexpr (is_integral_v<T>) {
            auto valid = [](T v) { return (v < 0 ? -U(v) : U(v)) <= (U(1) << 62); };
            assert(valid(a) && valid(b));
        }
#endif
        if (id == -1) id = next_id;
        assert(id >= 0 && next_id < numeric_limits<int>::max());
        ++next_id;
        P p{a, b, id};
        if (!empty()) {
            const auto &tail = line(last - 1);
            if (tail.first == a) {
                if (get_max ? tail.second >= b : tail.second <= b) return id;
                --last;
            } else if (size() == 1) {
                reverse_order = get_max ? tail.first > a : tail.first < a;
            } else {
                assert(reverse_order == (get_max ? tail.first > a : tail.first < a));
            }
            while (size() >= 2) {
                const auto &u = line(last - 2), &v = line(last - 1);
                if (!(reverse_order ? check(p, v, u) : check(u, v, p))) break;
                --last;
            }
        }
        if (first >= width / 2 && first >= size()) {
            last -= first;
            for (unsigned i = 0; i < last; ++i) line(i) = line(i + first);
            for (unsigned i = 1; i * width < last; ++i) update_border(i);
            first = 0;
        }
        unsigned i = last / width, j = last % width;
        if (i == rows.size()) {
            rows.emplace_back(width);
            borders.emplace_back();
        }
        rows[i][j] = p;
        if (!j && i) update_border(i);
        ++last;
        return id;
    }

    static T val(const P &line, T x) {
        if constexpr (is_integral_v<T>) {
            U y = U(line.first) * U(x) + U(line.second);
            return y <= U(numeric_limits<T>::max()) ? T(y) : T(-1 - T(~y));
        } else return line.first * x + line.second;
    }

private:
    static pair<T, int> missing() { return {T(get_max ? -INF<T> : INF<T>), -1}; }
    pair<T, int> result(const P &line, T x) const { return {val(line, x), line.id}; }

    pair<T, int> consume(T x, bool front) {
        if (empty()) return missing();
        if (front) {
            while (size() > 1 && better(line(first + 1), line(first), x)) ++first;
            return result(line(first), x);
        }
        while (size() > 1 && better(line(last - 2), line(last - 1), x)) --last;
        return result(line(last - 1), x);
    }

    template<bool Small = false>
    static bool better(const P &a, const P &b, T x) {
        if constexpr (is_integral_v<T> && (Small || sizeof(T) <= 4)) {
            using I = conditional_t<is_signed_v<T>, long long, unsigned long long>;
            auto u = I(a.first) * x + a.second, v = I(b.first) * x + b.second;
            return get_max ? u >= v : u <= v;
        } else if constexpr (is_integral_v<T>) {
#ifdef __SIZEOF_INT128__
            __int128 u = __int128(a.first) * x + a.second, v = __int128(b.first) * x + b.second;
#else
            auto u = product(a.first, b.first, x, 0), v = product(b.second, a.second, 1, 0);
#endif
            return get_max ? u >= v : u <= v;
        } else return get_max ? val(a, x) >= val(b, x) : val(a, x) <= val(b, x);
    }

    template<bool Reverse, bool Small = false>
    pair<T, int> lookup(T x) const {
        auto advance = [&](const P &a, const P &b) {
            return Reverse ? !better<Small>(a, b, x) : better<Small>(b, a, x);
        };
        unsigned block = first / width, right = (last - 1) / width;
        for (unsigned len = right - block + 1; len > 1; len -= len / 2) {
            unsigned m = block + len / 2;
            if constexpr (is_integral_v<T>) {
                if (x == numeric_limits<T>::max()) {
                    if (advance(line(m * width - 1), line(m * width))) block = m;
                } else if ((borders[m - 1] <= x) != Reverse) block = m;
            } else if (advance(borders[m - 1].first, borders[m - 1].second)) block = m;
        }
        auto a = rows[block].data();
        unsigned l = max(first, block * width) - block * width;
        unsigned r = min(last - block * width, width);
        for (unsigned len = r - l; len > 1; len -= len / 2) {
            unsigned m = l + len / 2;
            if (advance(a[m - 1], a[m])) l = m;
        }
        return result(a[l], x);
    }

public:
    pair<T, int> query_with_id(T x) const {
        if (empty()) return missing();
        if (size() == 1) return result(line(first), x);
        if constexpr (is_integral_v<T> && sizeof(T) > 4) {
            constexpr U limit = (U(1) << 31) - 1;
            auto small = [](T t) {
                if constexpr (is_signed_v<T>) return U(t) + limit <= 2 * limit;
                else return U(t) <= limit;
            };
            if (small(x) && small(line(first).first) && small(line(last - 1).first))
                return reverse_order ? lookup<true, true>(x) : lookup<false, true>(x);
        }
        return reverse_order ? lookup<true>(x) : lookup<false>(x);
    }

    pair<T, int> query_increase_with_id(T x) { return consume(x, !reverse_order); }
    pair<T, int> query_decrease_with_id(T x) { return consume(x, reverse_order); }

    T query(T x) const { return query_with_id(x).first; }
    T query_increase(T x) { return query_increase_with_id(x).first; }
    T query_decrease(T x) { return query_decrease_with_id(x).first; }
};

#endif

/**
 * @brief CHT (傾きが単調な直線集合)
 */
