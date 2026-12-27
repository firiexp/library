#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_INTERVAL_INTERVAL_SET_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_INTERVAL_INTERVAL_SET_CPP

#include "../../util/internal/sse2.cpp"

template<class T, class SumT = long long>
class IntervalSet {
public:
    struct Interval {
        T l, r;
    };

private:
    static constexpr int capacity = 32, fan = 16;

    template<class V, int C>
    struct Page {
        int up = -1, n = 1;
        V a[C];
        template<size_t... I>
        Page(const V &v, index_sequence<I...>) : a{(void(I), v)...} {}
        explicit Page(const V &v) : Page(v, make_index_sequence<C>{}) {}
    };

    struct Leaf : Page<Interval, capacity> {
        int prev = -1, next = -1;
        using Page<Interval, capacity>::Page;
    };

    struct Node : Page<T, fan> {
        int child[fan]{};
        using Page<T, fan>::Page;
        int index(int id) const {
            int i = 0;
            while (child[i] != id) {
                ++i;
                assert(i < this->n);
            }
            return i;
        }
    };

    struct Leaves {
        static constexpr int group = 128;
        vector<vector<Leaf>> pages;
        int n = 0;
        int size() const { return n; }
        Leaf& operator[](int i) { return pages[i / group][i % group]; }
        const Leaf& operator[](int i) const { return pages[i / group][i % group]; }
        void emplace_back(const Interval &x) {
            if (n % group == 0) {
                pages.emplace_back();
                if (n) pages.back().reserve(group);
            }
            pages.back().emplace_back(x);
            ++n;
        }
    } leaves;
    vector<Node> nodes;
    int root = -1, head = -1, tail = -1, count = 0;
    SumT total = 0;

    static SumT length(T l, T r) {
#if defined(__SIZEOF_INT128__)
        if constexpr ((is_same_v<T, __int128_t> || is_same_v<T, __uint128_t>) &&
                      (is_integral_v<SumT> || is_same_v<SumT, __int128_t> || is_same_v<SumT, __uint128_t>))
            return static_cast<SumT>(__uint128_t(r) - __uint128_t(l));
        else
#endif
        if constexpr (is_integral_v<T> && !is_same_v<T, bool> && is_integral_v<SumT>) {
            using U = make_unsigned_t<T>;
            return static_cast<SumT>(U(U(r) - U(l)));
        } else return static_cast<SumT>(r) - static_cast<SumT>(l);
    }

    static Interval missing() { return {T(-1), T(-1)}; }

    template<bool touch, bool left = false, class V>
    static int bound(const V *a, int n, const T &x) {
        constexpr bool leaf = is_same_v<V, Interval>;
        assert(0 < n && n <= (leaf ? capacity : fan));
        auto before = [&](int i) {
            if constexpr (left) return !(x < a[i].l);
            else if constexpr (leaf) return touch ? a[i].r < x : !(x < a[i].r);
            else return !(x < a[i]);
        };
#if FIRIEXP_HAS_SSE2 && (defined(__GNUC__) || defined(__clang__))
        if constexpr (is_same_v<T, int> && sizeof(T) == 4 && sizeof(Interval) == 8) {
            static_assert(fan == 16 && capacity == 32);
            int offset = 0;
            if constexpr (leaf) {
                offset = 16 * (int(n > 16) & int(before(15)));
                n = min(16, n - offset);
            }
            auto v = _mm_set1_epi32(x);
            auto cmp = [&](int i) {
                const V *p = a + offset + 4 * i;
                auto u = _mm_loadu_si128((const __m128i*)p);
                if constexpr (leaf) {
                    auto w = _mm_loadu_si128((const __m128i*)(p + 2));
                    u = _mm_castps_si128(_mm_shuffle_ps(_mm_castsi128_ps(u), _mm_castsi128_ps(w), left ? 0x88 : 0xdd));
                }
                return touch ? _mm_cmpgt_epi32(v, u) : _mm_cmpgt_epi32(u, v);
            };
            auto lo = _mm_packs_epi32(cmp(0), cmp(1));
            auto hi = leaf && n <= 8 ? lo : _mm_packs_epi32(cmp(2), cmp(3));
            unsigned bits = _mm_movemask_epi8(_mm_packs_epi16(lo, hi));
            if (touch) bits = ~bits;
            if constexpr (!leaf) bits &= ~1u;
            return offset + __builtin_ctz(bits | (1u << n));
        }
#endif
        int i = leaf ? 0 : 1;
        for (int w = n + 1 - i; w > 1; w -= w / 2) {
            int m = i + w / 2;
            if (before(m - 1)) i = m;
        }
        return i;
    }

    template<bool touch, bool left = false>
    pair<int, int> locate(const T &x) const {
        if (tail < 0) return {-1, 0};
        int t = root;
        if constexpr (!left) {
            if (t < 0) {
                const T &r = leaves[tail].a[leaves[tail].n - 1].r;
                if (touch ? r < x : !(x < r)) return {-1, 0};
                const T &first = leaves[head].a[0].r;
                if (touch ? !(first < x) : x < first) return {head, 0};
            }
        }
        while (t < 0) {
            const auto &b = nodes[~t];
            int i = bound<false>(b.a, b.n, x) - 1;
            assert(0 <= i && i < b.n);
            t = b.child[i];
        }
        const auto &b = leaves[t];
        int i = bound<touch, left>(b.a, b.n, x);
        if constexpr (left) return i ? pair{t, i - 1} : pair{-1, 0};
        else return i == b.n ? pair{b.next, 0} : pair{t, i};
    }

    int& parent(int t) { return t < 0 ? nodes[~t].up : leaves[t].up; }

    const T& key(int t) const {
        return t < 0 ? nodes[~t].a[0] : leaves[t].a[0].l;
    }

    void rekey(int t) {
        while (parent(t) >= 0) {
            int p = parent(t);
            auto &b = nodes[p];
            int i = b.index(t);
            b.a[i] = key(t);
            if (i) break;
            t = ~p;
        }
    }

    void attach(int t, int u) {
        int p = parent(t);
        if (p < 0) {
            p = int(nodes.size());
            T l = key(t);
            nodes.emplace_back(l);
            root = ~p;
            parent(t) = p;
            nodes[p].child[0] = t;
        }
        auto &b = nodes[p];
        int i = b.child[b.n - 1] == t ? b.n : b.index(t) + 1;
        copy_backward(b.a + i, b.a + b.n, b.a + b.n + 1);
        copy_backward(b.child + i, b.child + b.n, b.child + b.n + 1);
        b.a[i] = key(u);
        b.child[i] = u;
        parent(u) = p;
        if (++b.n < fan) return;
        int v = int(nodes.size());
        T l = b.a[fan / 2];
        nodes.emplace_back(l);
        auto &a = nodes[p], &c = nodes[v];
        a.n = c.n = fan / 2;
        copy_n(a.a + a.n, c.n, c.a);
        copy_n(a.child + a.n, c.n, c.child);
        for (int j = 0; j < c.n; ++j) parent(c.child[j]) = v;
        attach(~p, ~v);
    }

    void unlink(int t) {
        int u = leaves[t].prev, v = leaves[t].next;
        if (u < 0) head = v;
        else leaves[u].next = v;
        if (v < 0) tail = u;
        else leaves[v].prev = u;
        while (parent(t) >= 0) {
            int p = parent(t);
            auto &b = nodes[p];
            int i = b.index(t);
            copy(b.a + i + 1, b.a + b.n, b.a + i);
            copy(b.child + i + 1, b.child + b.n, b.child + i);
            t = ~p;
            if (--b.n) {
                if (i == 0) rekey(t);
                break;
            }
        }
    }

    void put(int t, int i, Interval value) {
        assert(count < numeric_limits<int>::max());
        ++count;
        if (head < 0) {
            root = head = tail = int(leaves.size());
            leaves.emplace_back(value);
            return;
        }
        if (!i && t != head) {
            t = t < 0 ? tail : leaves[t].prev;
            i = leaves[t].n;
        }
        if (leaves[t].n == capacity) {
            int u = int(leaves.size());
            leaves.emplace_back(value);
            auto &a = leaves[t], &b = leaves[u];
            b.prev = t;
            b.next = a.next;
            if (a.next < 0) tail = u;
            else leaves[a.next].prev = u;
            a.next = u;
            if (u == tail && i == capacity) return attach(t, u);
            a.n = b.n = capacity / 2;
            copy_n(a.a + a.n, b.n, b.a);
            attach(t, u);
            if (i >= a.n) i -= a.n, t = u;
        }
        auto &b = leaves[t];
        if (i < b.n) copy_backward(b.a + i, b.a + b.n, b.a + b.n + 1);
        b.a[i] = value;
        ++b.n;
        if (i == 0 && t != head) rekey(t);
    }

    void compact() {
        if (count == 0) return clear();
        if (leaves.size() <= count / (capacity / 8) + 4) return;
        IntervalSet next;
        for (const auto &s : *this) next.put(-1, 0, s);
        next.total = total;
        *this = std::move(next);
    }

    template<bool join>
    void consume(int t, int i, T &r, SumT &sum) {
        while (t >= 0) {
            auto &b = leaves[t];
            int j = i;
            while (j < b.n) {
                const auto &s = b.a[j];
                if constexpr (join) {
                    if (r < s.l) break;
                    r = max(r, s.r);
                    sum -= length(s.l, s.r);
                } else {
                    if (r < s.r) break;
                    sum += length(s.l, s.r);
                }
                ++j;
            }
            bool done = j < b.n;
            if constexpr (!join) {
                if (done && b.a[j].l < r) {
                    sum += length(b.a[j].l, r);
                    b.a[j].l = r;
                }
            }
            count -= j - i;
            if (i != j) {
                copy(b.a + j, b.a + b.n, b.a + i);
                b.n -= j - i;
                if (!b.n) unlink(t);
            }
            if (done) {
                if (i == 0 && t != head && (!join || j)) rekey(t);
                break;
            }
            t = b.next;
            i = 0;
        }
    }

    void swap_with(IntervalSet &other) {
        swap(leaves, other.leaves);
        nodes.swap(other.nodes);
        swap(root, other.root);
        swap(head, other.head);
        swap(tail, other.tail);
        swap(count, other.count);
        SumT saved = total;
        total = other.total;
        other.total = saved;
    }

public:
    class const_iterator {
        friend class IntervalSet;
        const IntervalSet *owner = nullptr;
        int t = -1, i = 0;
        const_iterator(const IntervalSet *owner, int t, int i = 0) : owner(owner), t(t), i(i) {}

    public:
        using iterator_category = bidirectional_iterator_tag;
        using value_type = Interval;
        using difference_type = ptrdiff_t;
        using pointer = const Interval*;
        using reference = const Interval&;

        const_iterator() = default;
        reference operator*() const { return owner->leaves[t].a[i]; }
        pointer operator->() const { return &**this; }
        const_iterator& operator++() {
            const auto &b = owner->leaves[t];
            if (++i == b.n) t = b.next, i = 0;
            return *this;
        }
        const_iterator operator++(int) { auto old = *this; ++*this; return old; }
        const_iterator& operator--() {
            if (!i) {
                t = t < 0 ? owner->tail : owner->leaves[t].prev;
                i = owner->leaves[t].n;
            }
            --i;
            return *this;
        }
        const_iterator operator--(int) { auto old = *this; --*this; return old; }
        bool operator==(const const_iterator& o) const { return owner == o.owner && t == o.t && i == o.i; }
        bool operator!=(const const_iterator& o) const { return !(*this == o); }
    };

    IntervalSet() = default;
    IntervalSet(const IntervalSet&) = default;
    IntervalSet(IntervalSet&& other) { swap_with(other); }
    IntervalSet& operator=(IntervalSet other) {
        swap_with(other);
        return *this;
    }

    bool empty() const { return count == 0; }
    int size() const { return count; }
    SumT total_length() const { return total; }
    const_iterator begin() const { return {this, head}; }
    const_iterator end() const { return {this, -1}; }

    vector<Interval> intervals() const {
        vector<Interval> result;
        result.reserve(count);
        for (int t = head; t >= 0; t = leaves[t].next) {
            const auto &b = leaves[t];
            result.insert(result.end(), b.a, b.a + b.n);
        }
        return result;
    }

    bool contains(T x) const {
        if (empty()) return false;
        auto [t, i] = locate<false>(x);
        return t >= 0 && !(x < leaves[t].a[i].l);
    }

    Interval find_interval(T x) const {
        auto [t, i] = locate<false>(x);
        if (t < 0 || x < leaves[t].a[i].l) return missing();
        return leaves[t].a[i];
    }

    Interval insert(T l, T r) {
        if (!(l < r)) return {l, l};
        auto [t, i] = locate<true>(l);
        if (t < 0 || r < leaves[t].a[i].l) {
            total += length(l, r);
            put(t, i, {l, r});
            return {l, r};
        }
        auto &s = leaves[t].a[i];
        if (!(l < s.l) && !(s.r < r)) return s;
        total -= length(s.l, s.r);
        l = min(l, s.l);
        r = max(r, s.r);
        consume<true>(t, i + 1, r, total);
        total += length(l, r);
        bool moved = !i && l < s.l;
        s = {l, r};
        if (moved && t != head) rekey(t);
        compact();
        return {l, r};
    }

    SumT erase(T l, T r) {
        if (!(l < r)) return 0;
        auto [t, i] = locate<false>(l);
        if (t < 0 || !(leaves[t].a[i].l < r)) return 0;
        SumT removed = 0;
        auto &s = leaves[t].a[i];
        if (s.l < l) {
            T end = s.r;
            s.r = l;
            removed += length(l, min(end, r));
            if (r < end) put(t, i + 1, {r, end});
            if (end < r) consume<false>(t, i + 1, r, removed);
        } else consume<false>(t, i, r, removed);
        total -= removed;
        compact();
        return removed;
    }

    template<class Callback>
    void for_each_interval(T l, T r, Callback callback) const {
        if (!(l < r)) return;
        auto [t, i] = locate<false>(l);
        for (; t >= 0; t = leaves[t].next, i = 0) {
            const auto &b = leaves[t];
            for (; i < b.n; ++i) {
                if (!(b.a[i].l < r)) return;
                callback(max(l, b.a[i].l), min(r, b.a[i].r));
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
        for_each_interval(l, r, std::move(callback));
        return erase(l, r);
    }

    SumT covered_length(T l, T r) const {
        SumT res = 0;
        for_each_interval(l, r, [&](T a, T b) { res += length(a, b); });
        return res;
    }

    T mex(T x) const {
        auto [t, i] = locate<false>(x);
        return t < 0 || x < leaves[t].a[i].l ? x : leaves[t].a[i].r;
    }

    void clear() { *this = IntervalSet(); }

    Interval prev_interval(T x) const {
        if (empty()) return missing();
        auto [t, i] = locate<false, true>(x);
        return t < 0 ? missing() : leaves[t].a[i];
    }

    Interval next_interval(T x) const {
        if (empty()) return missing();
        auto [t, i] = locate<false>(x);
        return t < 0 ? missing() : leaves[t].a[i];
    }
};

#endif

/**
 * @brief 区間集合(Interval Set)
 */
