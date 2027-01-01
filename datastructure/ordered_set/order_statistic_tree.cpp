#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_ORDER_STATISTIC_TREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_ORDER_STATISTIC_TREE_CPP

namespace order_statistic_tree_detail {
template<class T>
inline constexpr bool direct = is_scalar_v<T>;
template<class T, class U>
inline constexpr bool direct<pair<T, U>> = is_arithmetic_v<T> && is_arithmetic_v<U> &&
    is_copy_assignable_v<pair<T, U>> && sizeof(pair<T, U>) <= 8;

template<class S, int B>
struct Sums { S sum[B]{}; };
template<int B>
struct Sums<void, B> {};
}

template<class T, class Compare = less<T>, class SumT = void>
class OrderStatisticTree {
    static constexpr int B = is_void_v<SumT> && sizeof(T) <= 4 ? 40 : 28;
    static constexpr int min_degree = B / 2 - 1;

    static constexpr bool inline_key = order_statistic_tree_detail::direct<T>;
    static constexpr bool scan = is_integral_v<T> && numeric_limits<T>::is_bounded &&
        (is_same_v<Compare, less<T>> || is_same_v<Compare, greater<T>>);
    static constexpr bool with_sum = !is_void_v<SumT>;
    using Key = conditional_t<inline_key, T, int>;
    using Sum = conditional_t<with_sum, SumT, int>;
    template<class S>
    using EnabledSum = enable_if_t<!is_void_v<S> && is_same_v<S, SumT>, S>;

    struct Page {
        int n = 0;
        Key keys[B]{};
        int end[B + 1]{};

        bool unit() const { return n == end[n]; }
        Key last() const { return keys[n - 1]; }
        int count(int i) const { return end[i + 1] - end[i]; }

        void add(int i, int delta) {
            for (int j = 1; j <= B; ++j) end[j] += (int(j > i) & int(j <= n)) * delta;
        }

        void pad(int limit = B) {
            fill(end + n + 1, end + limit + 1, numeric_limits<int>::max());
            if constexpr (scan) {
                constexpr auto stop = is_same_v<Compare, less<T>>
                    ? numeric_limits<T>::max() : numeric_limits<T>::lowest();
                fill(keys + n, keys + limit, stop);
            }
        }

        int select(int k) const {
            int i = 0;
            for (int j = 0; j < B; ++j) i += end[j + 1] <= k;
            return i;
        }
    };
    struct Inner : Page, order_statistic_tree_detail::Sums<SumT, B> {
        int child[B]{};
    };

    struct Step { int page, slot; };
    Compare comp;
    int root = 0, length = 0, free_page[2]{};
    Sum total = Sum(0);
    vector<Page> leaves;
    vector<Inner> branches;
    vector<T> keys;
    vector<int> unused;

    const T& value(const Key& k) const {
        if constexpr (inline_key) return k;
        else return keys[k];
    }

    template<class U>
    Key store(U&& x) {
        if constexpr (inline_key) return x;
        else {
            if (unused.empty()) {
                keys.push_back(std::forward<U>(x));
                return (int)keys.size() - 1;
            }
            int i = unused.back();
            unused.pop_back();
            keys[i] = std::forward<U>(x);
            return i;
        }
    }

    Page& page(int v) {
        if (v > 0) return leaves[v - 1];
        return branches[~v];
    }

    int make_page(bool branch) {
        int& next = free_page[branch];
        int v = next;
        if (v) {
            next = page(v).n;
            page(v).n = 0;
        } else if (branch) {
            v = ~int(branches.size());
            branches.emplace_back();
        } else {
            leaves.emplace_back();
            v = int(leaves.size());
        }
        page(v).pad();
        return v;
    }

    void swap_data(OrderStatisticTree& o) noexcept(is_nothrow_swappable_v<Sum>) {
        using std::swap;
        swap(root, o.root);
        swap(length, o.length);
        swap(total, o.total);
        swap(free_page, o.free_page);
        leaves.swap(o.leaves);
        branches.swap(o.branches);
        keys.swap(o.keys);
        unused.swap(o.unused);
    }

    void recycle(int v) {
        int& next = free_page[v < 0];
        page(v).n = next;
        next = v;
    }

    template<bool changing>
    int lower(const Page& p, const T& x, int n) const {
        if constexpr (scan) {
            if constexpr (changing) {
                if (!n || !comp(p.keys[0], x)) return 0;
                if (comp(p.keys[n - 1], x)) return n;
            }
            if (n <= 4) {
                int i = 0;
                for (int j = 0; j < 4; ++j) i += int(comp(p.keys[j], x));
                return min(n, i);
            }
            int i = 0;
            for (int j = 0; j < B; ++j) i += int(comp(p.keys[j], x));
            return min(n, i);
        }
        int i = 0;
        while (i < n) {
            int m = (i + n) / 2;
            if (comp(value(p.keys[m]), x)) i = m + 1;
            else n = m;
        }
        return i;
    }

    void set_child(int v, int i, int c) {
        auto& a = branches[~v];
        auto& b = page(c);
        a.child[i] = c;
        a.keys[i] = b.last();
        a.end[i + 1] = a.end[i] + b.end[b.n];
        if constexpr (with_sum) {
            Sum sum(0);
            if (c > 0) {
                for (int j = 0; j < b.n; ++j) sum += Sum(value(b.keys[j])) * b.count(j);
            } else {
                for (int j = 0; j < b.n; ++j) sum += branches[~c].sum[j];
            }
            a.sum[i] = sum;
        }
    }

    template<class P>
    static void transfer(P& a, int i, P& b, int j, int k, int offset = 0) {
        if (k == 0) return;
        auto copy_slots = [&](auto* src, auto* dst) {
            if (&a == &b && i < j) move_backward(src + i, src + i + k, dst + j + k);
            else std::move(src + i, src + i + k, dst + j);
        };
        copy_slots(a.keys, b.keys);
        copy_slots(a.end + 1, b.end + 1);
        if (offset) {
            for (int t = j + 1; t <= j + k; ++t) b.end[t] += offset;
        }
        if constexpr (is_same_v<P, Inner>) {
            copy_slots(a.child, b.child);
            if constexpr (with_sum) copy_slots(a.sum, b.sum);
        }
    }

    void balance(int l, int r, int left) {
        if (l > 0) balance_pair(leaves[l - 1], leaves[r - 1], left);
        else balance_pair(branches[~l], branches[~r], left);
    }

    template<class P>
    void balance_pair(P& a, P& b, int left) {
        int shift = left - a.n;
        if (shift > 0) {
            transfer(b, 0, a, a.n, shift, a.end[a.n]);
            transfer(b, shift, b, 0, b.n - shift, -b.end[shift]);
        } else if (shift < 0) {
            transfer(b, 0, b, -shift, b.n, a.end[a.n] - a.end[left]);
            transfer(a, left, b, 0, -shift, -a.end[left]);
        }
        a.n += shift;
        b.n -= shift;
        a.pad();
        b.pad();
    }

    void repair(int v, int i) {
        auto& p = branches[~v];
        if (i > 0) --i;
        int a = p.child[i], b = p.child[i + 1];
        int all = page(a).n + page(b).n;
        bool merge = all <= 2 * min_degree;
        balance(a, b, merge ? all : all / 2);
        if (merge) {
            transfer(p, i + 2, p, i + 1, p.n - i - 2);
            --p.n;
            p.pad(p.n + 1);
            recycle(b);
        }
        set_child(v, i, a);
        if (!merge) set_child(v, i + 1, b);
    }

    template<bool adding>
    void propagate(const Step* path, int v, int h, Sum k) {
        constexpr int delta = adding ? 1 : -1;
        while (h) {
            auto [t, i] = path[--h];
            branches[~t].add(i, delta);
            if (adding && page(v).n == B) {
                int r = make_page(v < 0);
                balance(v, r, B / 2);
                auto& a = branches[~t];
                transfer(a, i + 1, a, i + 2, a.n - i - 1);
                ++a.n;
                set_child(t, i, v);
                set_child(t, i + 1, r);
            } else if (!adding && page(v).n < min_degree) {
                repair(t, i);
            } else {
                auto& a = branches[~t];
                a.keys[i] = page(v).last();
                if constexpr (with_sum) {
                    if (adding) a.sum[i] += k;
                    else a.sum[i] -= k;
                }
            }
            v = t;
        }
        if (adding && page(v).n == B) {
            int r = make_page(v < 0);
            balance(v, r, B / 2);
            root = make_page(true);
            branches[~root].n = 2;
            set_child(root, 0, v);
            set_child(root, 1, r);
        } else if (!adding && v < 0 && branches[~v].n == 1) {
            root = branches[~v].child[0];
            recycle(v);
        }
    }

    template<bool changing, class F>
    Step locate(const T& x, F visit) const {
        int v = root;
        bool bounded = false;
        while (v < 0) {
            const auto& p = branches[~v];
            int i = lower<changing>(p, x, p.n - 1);
            if constexpr (!scan) bounded |= i + 1 < p.n;
            visit(v, i);
            v = p.child[i];
        }
        const auto& p = leaves[v - 1];
        return {v, lower<changing>(p, x, p.n - bounded)};
    }

    template<bool adding>
    bool change(const T& x) {
        if (!root) {
            if (!adding) return false;
            root = make_page(false);
        }
        Step path[numeric_limits<int>::digits];
        int h = 0;
        auto [v, at] = locate<true>(x, [&](int t, int i) { path[h++] = {t, i}; });
        auto& leaf = leaves[v - 1];
        bool found = at < leaf.n && !comp(x, value(leaf.keys[at]));
        constexpr int delta = adding ? 1 : -1;
        if (!adding && !found) return false;
        Sum k(0);
        if constexpr (with_sum) {
            k = Sum(found ? value(leaf.keys[at]) : x);
            if (adding) total += k;
            else total -= k;
        }
        length += delta;
        int n = leaf.n;
        if (adding && !found) {
            move_backward(leaf.keys + at, leaf.keys + n, leaf.keys + n + 1);
            leaf.keys[at] = store(x);
            if (leaf.unit()) leaf.end[n + 1] = n + 1;
            else {
                for (int j = n; j >= at; --j) leaf.end[j + 1] = leaf.end[j] + 1;
            }
            ++leaf.n;
        } else if (!adding && leaf.count(at) == 1) {
            if constexpr (!inline_key) unused.push_back(leaf.keys[at]);
            std::move(leaf.keys + at + 1, leaf.keys + n, leaf.keys + at);
            if (!leaf.unit()) {
                for (int j = at + 1; j < n; ++j) leaf.end[j] = leaf.end[j + 1] - 1;
            }
            --leaf.n;
            leaf.pad(n);
        } else leaf.add(at, delta);
        if (h || (adding && leaf.n == B)) propagate<adding>(path, v, h, k);
        return true;
    }

public:
    explicit OrderStatisticTree(Compare cmp = Compare()) : comp(cmp) {}

    explicit OrderStatisticTree(vector<T> a, Compare cmp = Compare()) : comp(cmp) {
        if (a.empty()) return;
        assert(a.size() <= size_t(numeric_limits<int>::max()));
        if (!is_sorted(a.begin(), a.end(), comp)) stable_sort(a.begin(), a.end(), comp);
        length = a.size();
        int distinct = 1;
        for (int i = 1; i < length; ++i) distinct += comp(a[i - 1], a[i]);
        reserve(distinct);
        vector<int> level{make_page(false)};
        for (int i = 0; i < length; ) {
            int j = i + 1;
            while (j < length && !comp(a[i], a[j])) ++j;
            if (leaves[level.back() - 1].n == B - 1) level.push_back(make_page(false));
            auto& leaf = leaves[level.back() - 1];
            int n = leaf.n++;
            leaf.end[n + 1] = leaf.end[n] + (j - i);
            if constexpr (with_sum) total += Sum(a[i]) * (j - i);
            leaf.keys[n] = store(std::move(a[i]));
            i = j;
        }
        while (level.size() > 1) {
            int count = level.size();
            if (page(level.back()).n < B / 2) balance(level[count - 2], level.back(), B / 2);
            vector<int> top;
            for (int c : level) {
                if (top.empty() || branches[~top.back()].n == B - 1) top.push_back(make_page(true));
                int v = top.back();
                set_child(v, branches[~v].n++, c);
            }
            level.swap(top);
        }
        root = level.front();
    }

    OrderStatisticTree(const OrderStatisticTree&) = default;
    OrderStatisticTree(OrderStatisticTree&& other)
        noexcept(is_nothrow_copy_constructible_v<Compare> && is_nothrow_constructible_v<Sum, int> &&
                 is_nothrow_swappable_v<Sum>) : comp(other.comp) {
        swap_data(other);
    }

    friend void swap(OrderStatisticTree& a, OrderStatisticTree& b)
        noexcept(is_nothrow_swappable_v<Compare> && is_nothrow_swappable_v<Sum>) {
        using std::swap;
        swap(a.comp, b.comp);
        a.swap_data(b);
    }

    OrderStatisticTree& operator=(OrderStatisticTree other)
        noexcept(is_nothrow_swappable_v<Compare> && is_nothrow_swappable_v<Sum>) {
        swap(*this, other);
        return *this;
    }

    void reserve(int capacity) {
        assert(capacity >= 0);
        int slots = capacity / min_degree;
        leaves.reserve(slots + 1);
        branches.reserve(slots / (min_degree - 1) + 1);
        if constexpr (!inline_key) keys.reserve(capacity);
    }

    int size() const { return length; }
    bool empty() const { return length == 0; }
    void insert(const T& x) {
        assert(length < numeric_limits<int>::max());
        change<true>(x);
    }
    bool erase_one(const T& x) { return change<false>(x); }

    int count(const T& x) const {
        if (!length) return 0;
        auto [v, i] = locate<false>(x, [](int, int) {});
        const auto& p = leaves[v - 1];
        return i < p.n && !comp(x, value(p.keys[i])) ? p.count(i) : 0;
    }

    bool contains(const T& x) const { return count(x) != 0; }

    int order_of_key(const T& x) const {
        if (!length) return 0;
        int res = 0;
        auto [v, i] = locate<false>(x, [&](int t, int j) { res += branches[~t].end[j]; });
        return res + leaves[v - 1].end[i];
    }

    T find_by_order(int k) const {
        assert(0 <= k && k < size());
        int v = root;
        while (v < 0) {
            const auto& p = branches[~v];
            int i = p.select(k);
            k -= p.end[i];
            v = p.child[i];
        }
        const auto& p = leaves[v - 1];
        return value(p.keys[p.unit() ? k : p.select(k)]);
    }

    template<class S = SumT>
    EnabledSum<S> total_sum() const { return total; }

    template<class S = SumT>
    EnabledSum<S> sum_k(int k) const {
        if (k <= 0) return S(0);
        if (k >= size()) return total;
        S res(0);
        int v = root;
        while (v < 0) {
            if (!k) return res;
            const auto& p = branches[~v];
            int i = 0;
            while (k >= p.end[i + 1]) res += p.sum[i++];
            k -= p.end[i];
            v = p.child[i];
        }
        const auto& leaf = leaves[v - 1];
        if (leaf.unit()) {
            for (int i = 0; i < k; ++i) res += S(value(leaf.keys[i]));
            return res;
        }
        int i = 0;
        while (leaf.end[i + 1] <= k) {
            res += S(value(leaf.keys[i])) * leaf.count(i);
            ++i;
        }
        if (k > leaf.end[i]) res += S(value(leaf.keys[i])) * (k - leaf.end[i]);
        return res;
    }
};

#endif

/**
 * @brief 順序木(Order Statistic Tree)
 */
