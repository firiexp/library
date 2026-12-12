#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_INTERVAL_MAP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_INTERVAL_MAP_CPP

template<class T>
class IntervalMap {
    long long n;
    map<long long, T> runs;

public:
    struct Interval {
        long long l, r;
        T value;
    };

    IntervalMap(long long n, const T &value) : n(n) {
        assert(n >= 0);
        if (n > 0) runs.emplace(0, value);
    }

    explicit IntervalMap(const vector<T> &values) : n(values.size()) {
        for (long long i = 0; i < n; ++i) {
            if (i == 0 || !(values[i - 1] == values[i])) {
                runs.emplace_hint(runs.end(), i, values[i]);
            }
        }
    }

    long long size() const {
        return runs.size();
    }

    bool contains(long long x) const {
        return 0 <= x && x < n;
    }

    Interval find_interval(long long x) const {
        assert(contains(x));
        auto it = prev(runs.upper_bound(x));
        auto after = next(it);
        return {it->first, after == runs.end() ? n : after->first, it->second};
    }

    T get(long long position) const {
        assert(contains(position));
        return prev(runs.upper_bound(position))->second;
    }

    template<class Callback>
    void for_each_interval(long long l, long long r, Callback callback) const {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return;
        auto it = prev(runs.upper_bound(l));
        while (l < r) {
            auto following = next(it);
            long long end = following == runs.end() ? r : min(r, following->first);
            callback(l, end, it->second);
            l = end;
            it = following;
        }
    }

    template<class Callback>
    void assign(long long l, long long r, T value, Callback callback) {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return;
        auto first = prev(runs.upper_bound(l));
        auto last = first, after = next(first);
        while (true) {
            const long long &begin = max(l, last->first);
            const long long &end = after == runs.end() ? r : min(r, after->first);
            callback(begin, end, std::as_const(last->second));
            if (end == r) break;
            last = after++;
        }
        if (first == last && first->first < l && first->second == value) return;

        if (r < (after == runs.end() ? n : after->first)) {
            if (!static_cast<bool>(last->second == value)) after = runs.emplace_hint(after, r, last->second);
        } else if (after != runs.end() && after->second == value) {
            ++after;
        }
        if (first->first < l) ++first;
        bool join_left = first != runs.begin() && prev(first)->second == value;
        if constexpr (is_trivially_copyable_v<T> && is_trivially_move_assignable_v<T>) {
            if (!join_left && first != after && first->first == l) {
                first->second = std::move(value);
                runs.erase(next(first), after);
                return;
            }
        }
        runs.erase(first, after);
        if (!join_left) runs.emplace_hint(after, l, std::move(value));
    }

    void assign(long long l, long long r, T value) {
        assign(l, r, std::move(value), [](long long, long long, const T &) {});
    }
};

#endif

/**
 * @brief Interval Map
 */
