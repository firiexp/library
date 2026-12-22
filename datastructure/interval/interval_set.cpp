#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_INTERVAL_INTERVAL_SET_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_INTERVAL_INTERVAL_SET_CPP

template<class T, class SumT = long long>
class IntervalSet {
public:
    struct Interval {
        T l, r;
    };

private:
    static constexpr int capacity = 64;
    using Block = vector<Interval>;
    using Tree = map<T, Block>;
    using Iterator = typename Tree::iterator;
    Tree blocks;
    int count = 0;
    SumT total = 0;

    static SumT length(T l, T r) {
        if constexpr (is_integral_v<T> && !is_same_v<T, bool> && is_integral_v<SumT>) {
            using U = make_unsigned_t<T>;
            return static_cast<SumT>(U(U(r) - U(l)));
        } else return static_cast<SumT>(r) - static_cast<SumT>(l);
    }

    static Interval missing() { return {T(-1), T(-1)}; }

    template<bool touch, class Map>
    static auto locate(Map &tree, const T &x) {
        auto before = [&](const Interval &seg) { return touch ? seg.r < x : !(x < seg.r); };
        auto it = tree.begin();
        if (it == tree.end() || !before(it->second.front())) return pair{it, 0};
        if (tree.size() > 1 && before(it->second.back())) {
            auto last = prev(tree.end());
            if (before(last->second.back())) return pair{tree.end(), 0};
            it = prev(tree.upper_bound(x));
        }
        const auto &a = it->second;
        if (before(a.back())) return pair{next(it), 0};
        int i = 0, n = int(a.size());
        for (int width = n; width > 1; width -= width / 2) {
            int mid = i + width / 2;
            if (before(a[mid - 1])) i = mid;
        }
        return pair{it, i};
    }

    Iterator rekey(Iterator it) {
        auto node = blocks.extract(it++);
        node.key() = node.mapped().front().l;
        return blocks.insert(it, move(node));
    }

    void refresh(Iterator it) {
        auto &a = it->second;
        if (a.size() < capacity / 4 && blocks.size() > 1) {
            auto b = next(it);
            if (b != blocks.end() && a.size() + b->second.size() <= capacity) {
                a.insert(a.end(), b->second.begin(), b->second.end());
                blocks.erase(b);
            }
        }
        if (blocks.size() > 1 && (it->first < a[0].l || a[0].l < it->first)) rekey(it);
    }

    void put(Iterator it, int i, Interval value) {
        assert(count < numeric_limits<int>::max());
        ++count;
        if (i == 0 && it != blocks.begin()) {
            --it;
            i = int(it->second.size());
        }
        if (blocks.size() == 1 && it->second.size() == capacity) it = rekey(it);
        if (it == blocks.end() || (i == capacity && next(it) == blocks.end())) {
            auto &a = blocks.emplace_hint(blocks.end(), value.l, Block{})->second;
            a.reserve(capacity + 1);
            a.push_back(value);
            return;
        }
        auto &a = it->second;
        a.insert(a.begin() + i, value);
        if (a.size() > capacity) {
            auto &b = blocks.emplace_hint(next(it), a[capacity / 2].l, Block{})->second;
            b.reserve(capacity + 1);
            b.assign(a.begin() + capacity / 2, a.end());
            a.erase(a.begin() + capacity / 2, a.end());
        }
        if (i == 0) refresh(it);
    }

    template<bool join>
    void consume(Iterator it, int i, T &r, SumT &sum) {
        while (it != blocks.end()) {
            auto &a = it->second;
            int j = i;
            while (j < int(a.size())) {
                const auto &seg = a[j];
                if constexpr (join) {
                    if (r < seg.l) break;
                    r = max(r, seg.r);
                    sum -= length(seg.l, seg.r);
                } else {
                    if (r < seg.r) break;
                    sum += length(seg.l, seg.r);
                }
                ++j;
            }
            bool done = j < int(a.size());
            if constexpr (!join) {
                if (done && a[j].l < r) {
                    sum += length(a[j].l, r);
                    a[j].l = r;
                }
            }
            count -= j - i;
            if (i == 0 && !done) it = blocks.erase(it);
            else {
                if (i != j) a.erase(a.begin() + i, a.begin() + j);
                if (done) {
                    if (i == 0 || (!join && a.size() < capacity / 4)) refresh(it);
                    return;
                }
                ++it;
            }
            i = 0;
        }
    }

public:
    class const_iterator {
        friend class IntervalSet;
        typename Tree::const_iterator it;
        int i = 0;
        explicit const_iterator(typename Tree::const_iterator it, int i = 0) : it(it), i(i) {}

    public:
        using iterator_category = bidirectional_iterator_tag;
        using value_type = Interval;
        using difference_type = ptrdiff_t;
        using pointer = const Interval*;
        using reference = const Interval&;

        const_iterator() = default;
        reference operator*() const { return it->second[i]; }
        pointer operator->() const { return &it->second[i]; }
        const_iterator& operator++() {
            if (++i == int(it->second.size())) {
                ++it;
                i = 0;
            }
            return *this;
        }
        const_iterator operator++(int) { auto old = *this; ++*this; return old; }
        const_iterator& operator--() {
            if (i == 0) i = int((--it)->second.size());
            --i;
            return *this;
        }
        const_iterator operator--(int) { auto old = *this; --*this; return old; }
        bool operator==(const const_iterator& other) const { return it == other.it && i == other.i; }
        bool operator!=(const const_iterator& other) const { return !(*this == other); }
    };

    bool empty() const { return blocks.empty(); }
    int size() const { return count; }
    SumT total_length() const { return total; }
    const_iterator begin() const { return const_iterator(blocks.begin()); }
    const_iterator end() const { return const_iterator(blocks.end()); }

    vector<Interval> intervals() const {
        vector<Interval> result;
        result.reserve(count);
        for (const auto &b : blocks) result.insert(result.end(), b.second.begin(), b.second.end());
        return result;
    }

    bool contains(T x) const {
        if (empty()) return false;
        auto [it, i] = locate<false>(blocks, x);
        return it != blocks.end() && !(x < it->second[i].l);
    }

    Interval find_interval(T x) const {
        auto [it, i] = locate<false>(blocks, x);
        if (it == blocks.end() || x < it->second[i].l) return missing();
        return it->second[i];
    }

    Interval insert(T l, T r) {
        if (!(l < r)) return {l, l};
        auto [first, i] = locate<true>(blocks, l);
        if (first == blocks.end() || r < first->second[i].l) {
            total += length(l, r);
            put(first, i, {l, r});
            return {l, r};
        }
        auto &a = first->second;
        auto &seg = a[i];
        if (!(l < seg.l)) {
            if (!(seg.r < r)) return seg;
            if (i + 1 < int(a.size()) && !(a[i + 1].r < r)) {
                if (r < a[i + 1].l) {
                    total += length(seg.r, r);
                    seg.r = r;
                } else {
                    total += length(seg.r, a[i + 1].l);
                    seg.r = a[i + 1].r;
                    --count;
                    a.erase(a.begin() + i + 1);
                }
                Interval ret = seg;
                if (a.size() < capacity / 4 && blocks.size() > 1) refresh(first);
                return ret;
            }
        }
        total -= length(seg.l, seg.r);
        l = min(l, seg.l);
        r = max(r, seg.r);
        consume<true>(first, i + 1, r, total);
        total += length(l, r);
        bool moved = l < seg.l;
        seg = {l, r};
        if (moved || (blocks.size() > 1 && a.size() < capacity / 4)) refresh(first);
        return {l, r};
    }

    SumT erase(T l, T r) {
        if (!(l < r)) return 0;
        auto [it, i] = locate<false>(blocks, l);
        if (it == blocks.end() || !(it->second[i].l < r)) return 0;
        SumT removed = 0;
        auto &seg = it->second[i];
        if (seg.l < l) {
            T end = seg.r;
            seg.r = l;
            removed += length(l, min(end, r));
            if (r < end) put(it, i + 1, {r, end});
            if (end < r) consume<false>(it, i + 1, r, removed);
        } else if (i > 0 && !(seg.r < r)) {
            removed += length(seg.l, r);
            if (r < seg.r) seg.l = r;
            else {
                auto &a = it->second;
                a.erase(a.begin() + i);
                --count;
                if (a.size() < capacity / 4 && blocks.size() > 1) refresh(it);
            }
        } else consume<false>(it, i, r, removed);
        total -= removed;
        return removed;
    }

    template<class Callback>
    void for_each_interval(T l, T r, Callback callback) const {
        if (!(l < r)) return;
        auto [it, i] = locate<false>(blocks, l);
        for (; it != blocks.end(); ++it, i = 0) {
            const auto &a = it->second;
            for (; i < int(a.size()); ++i) {
                if (!(a[i].l < r)) return;
                callback(max(l, a[i].l), min(r, a[i].r));
            }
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
        for_each_interval(l, r, [&](T a, T b) { res += length(a, b); });
        return res;
    }

    T mex(T x) const {
        auto [it, i] = locate<false>(blocks, x);
        return it == blocks.end() || x < it->second[i].l ? x : it->second[i].r;
    }

    void clear() {
        blocks.clear();
        total = 0;
        count = 0;
    }

    Interval prev_interval(T x) const {
        if (empty()) return missing();
        auto [it, i] = locate<false>(blocks, x);
        const_iterator pos(it, i);
        if (pos != end() && !(x < pos->l)) return *pos;
        if (pos == begin()) return missing();
        return *--pos;
    }

    Interval next_interval(T x) const {
        if (empty()) return missing();
        auto [it, i] = locate<false>(blocks, x);
        return it == blocks.end() ? missing() : it->second[i];
    }
};

#endif

/**
 * @brief 区間集合(Interval Set)
 */
