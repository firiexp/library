#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_INTERVAL_INTERVAL_MAP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_INTERVAL_INTERVAL_MAP_CPP

namespace interval_map_detail {
template<class T>
class Runs {
    long long n;
    map<long long, T> runs;

public:
    struct Interval {
        long long l, r;
        T value;
    };

    Runs(long long n, const T &value) : n(n) {
        assert(n >= 0);
        if (n > 0) runs.emplace(0, value);
    }

    explicit Runs(const vector<T> &values) : n(values.size()) {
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

template<class T>
class Blocks {
    using Index = long long;
    static constexpr int capacity = 14;

    struct Block {
        vector<pair<Index, T>> data;

        int size() const { return data.size(); }
        void append(Index key, T value) { data.emplace_back(key, value); }

        int find(Index x) const {
            return int(upper_bound(data.begin(), data.end(), x,
                [](Index a, const auto &b) { return a < b.first; }) - data.begin()) - 1;
        }

        void move_suffix(int from, int to) {
            if (to < from) data.erase(data.begin() + to, data.begin() + from);
            else if (from < to) data.insert(data.begin() + from, to - from, {});
        }
    };

    using Tree = map<Index, Block>;
    using Iterator = typename Tree::iterator;
    Tree blocks;
    Index n, count = 0;
    T single{};

    template<class It>
    Index right(It it, int i) const {
        const auto &block = it->second;
        if (i + 1 < block.size()) return block.data[i + 1].first;
        ++it;
        return it == blocks.end() ? n : it->first;
    }

    void finish(Iterator it) {
        auto &block = it->second;
        if (block.size() == 0) {
            blocks.erase(it);
            return;
        }
        if (block.size() > capacity) {
            int mid = capacity / 2;
            auto &tail = blocks.try_emplace(next(it), block.data[mid].first)->second;
            for (int i = mid; i < block.size(); ++i) tail.append(block.data[i].first, block.data[i].second);
            block.data.resize(mid);
        }
        if (block.data[0].first != it->first) {
            auto hint = next(it);
            auto node = blocks.extract(it);
            node.key() = node.mapped().data[0].first;
            blocks.insert(hint, move(node));
        }
    }

public:
    struct Interval {
        Index l, r;
        T value;
    };

    Blocks(Index n, const T &value) : n(n), count(n > 0), single(value) {
        assert(n >= 0);
    }

    explicit Blocks(const vector<T> &values) : n(values.size()) {
        if (n == 0) return;
        single = values[0];
        count = 1;
        for (Index i = 1; i < n; ++i) {
            if (values[i - 1] == values[i]) continue;
            if (blocks.empty()) blocks.try_emplace(0).first->second.append(0, single);
            if (blocks.rbegin()->second.size() == capacity) blocks.try_emplace(blocks.end(), i);
            blocks.rbegin()->second.append(i, values[i]);
            ++count;
        }
    }

    Index size() const { return count; }
    bool contains(Index x) const { return 0 <= x && x < n; }

    T get(Index x) const {
        assert(contains(x));
        if (blocks.empty()) return single;
        const auto &block = prev(blocks.upper_bound(x))->second;
        return block.data[block.find(x)].second;
    }

    Interval find_interval(Index x) const {
        assert(contains(x));
        if (blocks.empty()) return {0, n, single};
        auto it = prev(blocks.upper_bound(x));
        const auto &block = it->second;
        int i = block.find(x);
        return {block.data[i].first, right(it, i), block.data[i].second};
    }

    template<class Callback>
    void for_each_interval(Index l, Index r, Callback callback) const {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return;
        if (blocks.empty()) {
            callback(l, r, single);
            return;
        }
        auto it = prev(blocks.upper_bound(l));
        int i = it->second.find(l);
        while (l < r) {
            Index end = min(r, right(it, i));
            callback(l, end, it->second.data[i].second);
            l = end;
            if (++i == it->second.size()) ++it, i = 0;
        }
    }

    template<class Callback>
    void assign(Index l, Index r, T value, Callback callback) {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return;
        if (blocks.empty()) {
            callback(as_const(l), as_const(r), as_const(single));
            if ((l == 0 && r == n) || single == value) {
                if (l == 0) single = value;
                return;
            }
            auto &block = blocks.try_emplace(0).first->second;
            block.data.reserve(l > 0 && r < n ? 4 : 2);
            if (l > 0) block.append(0, single);
            block.append(l, value);
            if (r < n) block.append(r, single);
            count = block.size();
            return;
        }

        auto first = prev(blocks.upper_bound(l)), last = first;
        auto &block = first->second;
        int i = block.find(l), j = i;
        Index pos = l, end;
        while (true) {
            end = right(last, j);
            callback(as_const(pos), min(end, r), as_const(last->second.data[j].second));
            if (end >= r) break;
            pos = end;
            if (++j == last->second.size()) ++last, j = 0;
        }
        if (first == last && i == j && block.data[i].first < l && block.data[i].second == value) return;

        int prefix = i + (block.data[i].first < l);
        bool join_left = prefix && block.data[prefix - 1].second == value;
        if (!prefix && first != blocks.begin()) {
            const auto &before = prev(first)->second;
            join_left = before.data[before.size() - 1].second == value;
        }
        T old = last->second.data[j++].second;
        bool restore = end > r && old != value;
        if (end == r && r < n) {
            if (j < last->second.size()) {
                if (last->second.data[j].second == value) ++j;
            } else if (next(last)->second.data[0].second == value) {
                ++last;
                j = 1;
            }
        }

        int kept = prefix + !join_left + restore;
        if (first == last) {
            if (kept == j && !join_left && !restore && block.data[prefix].first == l) {
                block.data[prefix] = {l, value};
                return;
            }
            count += kept - j;
            block.move_suffix(j, kept);
        } else {
            auto it = next(first);
            while (it != last) {
                count -= it->second.size();
                it = blocks.erase(it);
            }
            count += kept - block.size() - j;
            block.data.resize(kept);
            last->second.move_suffix(j, 0);
            finish(last);
        }
        if (!join_left) {
            block.data[prefix].first = l;
            block.data[prefix++].second = value;
        }
        if (restore) {
            block.data[prefix].first = r;
            block.data[prefix].second = old;
        }
        finish(first);
        if (count == 1) {
            single = blocks.begin()->second.data[0].second;
            blocks.clear();
        }
    }

    void assign(Index l, Index r, T value) {
        assign(l, r, value, [](Index, Index, const T &) {});
    }
};

template<class T>
using Storage = conditional_t<is_arithmetic_v<T> && is_same_v<T, remove_cv_t<T>>, Blocks<T>, Runs<T>>;
}

template<class T>
class IntervalMap : public interval_map_detail::Storage<T> {
    using Base = interval_map_detail::Storage<T>;

public:
    IntervalMap(long long n, const T &value) : Base(n, value) {}
    explicit IntervalMap(const vector<T> &values) : Base(values) {}
};

#endif

/**
 * @brief Interval Map
 */
