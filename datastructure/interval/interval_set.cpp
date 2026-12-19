#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_INTERVAL_INTERVAL_SET_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_INTERVAL_INTERVAL_SET_CPP

template<class T, class SumT = long long>
class IntervalSet {
public:
    struct Interval {
        T l, r;
    };

private:
    struct StoredInterval {
        mutable Interval value;
    };

    struct Compare {
        using is_transparent = void;

        bool operator()(const StoredInterval& a, const StoredInterval& b) const {
            return a.value.l < b.value.l;
        }
        bool operator()(const StoredInterval& a, const T& x) const {
            return a.value.l < x;
        }
        bool operator()(const T& x, const StoredInterval& a) const {
            return x < a.value.l;
        }
    };

    set<StoredInterval, Compare> st_;
    SumT total_ = 0;

    static SumT seg_len(const Interval& seg) {
        return static_cast<SumT>(seg.r) - static_cast<SumT>(seg.l);
    }

    typename set<StoredInterval, Compare>::const_iterator find_interval_it(T x) const {
        auto it = st_.upper_bound(x);
        if (it == st_.begin()) return st_.end();
        --it;
        if (it->value.l <= x && x < it->value.r) return it;
        return st_.end();
    }

public:
    class const_iterator {
        friend class IntervalSet;
        typename set<StoredInterval, Compare>::const_iterator it;
        explicit const_iterator(typename set<StoredInterval, Compare>::const_iterator it) : it(it) {}

    public:
        using iterator_category = bidirectional_iterator_tag;
        using value_type = Interval;
        using difference_type = ptrdiff_t;
        using pointer = const Interval*;
        using reference = const Interval&;

        const_iterator() = default;
        reference operator*() const { return it->value; }
        pointer operator->() const { return &it->value; }
        const_iterator& operator++() { ++it; return *this; }
        const_iterator operator++(int) { auto old = *this; ++*this; return old; }
        const_iterator& operator--() { --it; return *this; }
        const_iterator operator--(int) { auto old = *this; --*this; return old; }
        bool operator==(const const_iterator& other) const { return it == other.it; }
        bool operator!=(const const_iterator& other) const { return !(*this == other); }
    };

    IntervalSet() = default;

    bool empty() const {
        return st_.empty();
    }

    int size() const {
        return (int)st_.size();
    }

    SumT total_length() const {
        return total_;
    }

    const_iterator begin() const {
        return const_iterator(st_.begin());
    }

    const_iterator end() const {
        return const_iterator(st_.end());
    }

    vector<Interval> intervals() const {
        return vector<Interval>(begin(), end());
    }

    bool contains(T x) const {
        return find_interval_it(x) != st_.end();
    }

    Interval find_interval(T x) const {
        auto it = find_interval_it(x);
        if (it == st_.end()) return {-1, -1};
        return it->value;
    }

    Interval insert(T l, T r) {
        if (!(l < r)) return {l, l};

        auto it = st_.lower_bound(l);

        if (it != st_.begin()) {
            auto pit = prev(it);
            if (pit->value.r >= l) it = pit;
        }

        if (it != st_.end() && it->value.l <= l && r <= it->value.r) return it->value;
        if (it == st_.end() || r < it->value.l) {
            total_ += static_cast<SumT>(r) - static_cast<SumT>(l);
            return st_.insert(it, StoredInterval{{l, r}})->value;
        }

        l = min(l, it->value.l);
        r = max(r, it->value.r);
        total_ -= seg_len(it->value);
        auto first = it++;
        while (it != st_.end() && it->value.l <= r) {
            r = max(r, it->value.r);
            total_ -= seg_len(it->value);
            it = st_.erase(it);
        }

        total_ += static_cast<SumT>(r) - static_cast<SumT>(l);
        if (!(l < first->value.l)) {
            first->value.r = r;
            return first->value;
        }
        auto node = st_.extract(first);
        node.value().value = {l, r};
        return st_.insert(it, move(node))->value;
    }

    SumT erase(T l, T r) {
        if (!(l < r)) return 0;

        SumT removed = 0;

        auto it = st_.lower_bound(l);
        if (it != st_.begin()) --it;

        while (it != st_.end() && it->value.l < r) {
            if (it->value.r <= l) {
                ++it;
                continue;
            }

            Interval cur = it->value;
            T a = max(cur.l, l);
            T b = min(cur.r, r);
            removed += static_cast<SumT>(b) - static_cast<SumT>(a);

            if (cur.l < l) {
                it->value.r = l;
                ++it;
                if (r < cur.r) st_.insert(it, StoredInterval{{r, cur.r}});
            } else if (r < cur.r) {
                auto node = st_.extract(it++);
                node.value().value.l = r;
                st_.insert(it, move(node));
            } else {
                it = st_.erase(it);
            }
        }

        total_ -= removed;
        return removed;
    }

    template<class Callback>
    void for_each_interval(T l, T r, Callback callback) const {
        if (!(l < r)) return;
        auto it = st_.upper_bound(l);
        if (it != st_.begin() && l < prev(it)->value.r) --it;
        for (; it != st_.end() && it->value.l < r; ++it) {
            const Interval& seg = it->value;
            callback(max(l, seg.l), min(r, seg.r));
        }
    }

    template<class Callback>
    Interval insert(T l, T r, Callback callback) {
        T start = l;
        for_each_interval(l, r, [&](T a, T b) {
            if (start < a) callback(as_const(start), as_const(a));
            start = b;
        });
        if (start < r) callback(as_const(start), as_const(r));
        return insert(l, r);
    }

    template<class Callback>
    SumT erase(T l, T r, Callback callback) {
        for_each_interval(l, r, move(callback));
        return erase(l, r);
    }

    SumT covered_length(T l, T r) const {
        SumT res = 0;
        for_each_interval(l, r, [&](T a, T b) {
            res += static_cast<SumT>(b) - static_cast<SumT>(a);
        });
        return res;
    }

    T mex(T x) const {
        auto it = find_interval_it(x);
        if (it == st_.end()) return x;
        return it->value.r;
    }

    void clear() {
        st_.clear();
        total_ = 0;
    }

    Interval prev_interval(T x) const {
        auto it = st_.upper_bound(x);
        if (it == st_.begin()) return {-1, -1};
        --it;
        return it->value;
    }

    Interval next_interval(T x) const {
        auto it = st_.upper_bound(x);
        if (it != st_.begin()) {
            auto before = prev(it);
            if (x < before->value.r) return before->value;
        }
        if (it == st_.end()) return {-1, -1};
        return it->value;
    }
};

#endif

/**
 * @brief 区間集合(Interval Set)
 */
