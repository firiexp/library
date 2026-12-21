#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_ORDER_STATISTIC_TREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_ORDER_STATISTIC_TREE_CPP

namespace order_statistic_tree_detail {
template<class S, int B>
struct Sums { S sum[B]{}; };
template<int B>
struct Sums<void, B> {};
}

template<class T, class Compare = less<T>, class SumT = void>
class OrderStatisticTree {
    static constexpr int root = 0;
    static constexpr int B = 16;
    static constexpr int min_degree = B / 2 - 1;

    static constexpr int max_height() {
        int h = 1;
        for (int n = numeric_limits<int>::max() / 2; n >= min_degree; n /= min_degree) ++h;
        return h;
    }

    static constexpr bool inline_key = is_scalar_v<T>;
    static constexpr bool scan = inline_key &&
        (is_same_v<Compare, less<T>> || is_same_v<Compare, greater<T>>);
    static constexpr bool with_sum = !is_void_v<SumT>;
    using Key = conditional_t<inline_key, T, int>;
    using Sum = conditional_t<with_sum, SumT, int>;
    template<class S>
    using EnabledSum = enable_if_t<!is_void_v<S> && is_same_v<S, SumT>, S>;

    struct Page {
        int n = 0, link = -1;
        Key keys[B]{};
        int count[B]{};
    };
    struct Links : order_statistic_tree_detail::Sums<SumT, B> {
        int child[B]{};
    };

    struct Step { int page, slot; };
    Compare comp;
    int length = 0, free_page[2] = {-1, -1};
    Sum total = Sum(0);
    vector<Page> pages;
    vector<Links> links;
    vector<T> keys;
    vector<int> unused;

    const T& value(const Key& k) const {
        if constexpr (inline_key) return k;
        else return keys[k];
    }

    Key store(const T& x) {
        if constexpr (inline_key) return x;
        else {
            if (unused.empty()) {
                keys.push_back(x);
                return (int)keys.size() - 1;
            }
            int i = unused.back();
            unused.pop_back();
            keys[i] = x;
            return i;
        }
    }

    int make_page(bool branch) {
        int& next = free_page[branch];
        if (next != -1) {
            int v = next;
            next = pages[v].n;
            pages[v].n = 0;
            return v;
        }
        int v = pages.size();
        pages.emplace_back();
        if (branch) {
            pages[v].link = links.size();
            links.emplace_back();
        }
        return v;
    }

    void swap_data(OrderStatisticTree& o) noexcept(is_nothrow_swappable_v<Sum>) {
        using std::swap;
        swap(length, o.length);
        swap(total, o.total);
        swap(free_page, o.free_page);
        pages.swap(o.pages);
        links.swap(o.links);
        keys.swap(o.keys);
        unused.swap(o.unused);
    }

    void recycle(int v) {
        int& next = free_page[pages[v].link >= 0];
        pages[v].n = next;
        next = v;
    }

    int lower(const Page& p, const T& x, int n) const {
        if constexpr (scan) {
            int i = 0;
            while (i < n) {
                if (comp(p.keys[n - 1], x)) return n;
                --n;
                if (i == n || !comp(p.keys[i], x)) return i;
                ++i;
            }
            return i;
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
        auto& a = pages[v];
        auto& b = pages[c];
        auto& l = links[a.link];
        l.child[i] = c;
        a.keys[i] = b.keys[b.n - 1];
        int weight = 0;
        Sum sum(0);
        for (int j = 0; j < b.n; ++j) {
            weight += b.count[j];
            if constexpr (with_sum) {
                if (b.link < 0) sum += Sum(value(b.keys[j])) * b.count[j];
                else sum += links[b.link].sum[j];
            }
        }
        a.count[i] = weight;
        if constexpr (with_sum) l.sum[i] = sum;
    }

    void transfer(Page& a, int i, Page& b, int j, int k) {
        if (k == 0) return;
        auto copy_slots = [&](auto* src, auto* dst) {
            if (&a == &b && i < j) move_backward(src + i, src + i + k, dst + j + k);
            else move(src + i, src + i + k, dst + j);
        };
        copy_slots(a.keys, b.keys);
        copy_slots(a.count, b.count);
        if (a.link >= 0) {
            copy_slots(links[a.link].child, links[b.link].child);
            if constexpr (with_sum) copy_slots(links[a.link].sum, links[b.link].sum);
        }
    }

    void balance(int l, int r, int left) {
        auto& a = pages[l];
        auto& b = pages[r];
        int shift = left - a.n;
        if (shift > 0) {
            transfer(b, 0, a, a.n, shift);
            transfer(b, shift, b, 0, b.n - shift);
        } else if (shift < 0) {
            transfer(b, 0, b, -shift, b.n);
            transfer(a, left, b, 0, -shift);
        }
        a.n += shift;
        b.n -= shift;
    }

    void repair(int v, int i) {
        auto& p = pages[v];
        auto& l = links[p.link];
        if (i > 0) --i;
        int a = l.child[i], b = l.child[i + 1];
        int all = pages[a].n + pages[b].n;
        if (all <= 2 * min_degree) {
            balance(a, b, all);
            transfer(p, i + 2, p, i + 1, p.n - i - 2);
            --p.n;
            recycle(b);
        } else {
            balance(a, b, all / 2);
            set_child(v, i + 1, b);
        }
        set_child(v, i, a);
    }

    template<bool adding>
    void propagate(const Step* path, int v, int h, Sum k) {
        constexpr int delta = adding ? 1 : -1;
        while (h) {
            auto [t, i] = path[--h];
            if (adding && pages[v].n == B) {
                int r = make_page(pages[v].link >= 0);
                balance(v, r, B / 2);
                auto& a = pages[t];
                transfer(a, i + 1, a, i + 2, a.n - i - 1);
                ++a.n;
                set_child(t, i, v);
                set_child(t, i + 1, r);
            } else if (!adding && pages[v].n < min_degree) {
                repair(t, i);
            } else {
                auto& a = pages[t];
                a.keys[i] = pages[v].keys[pages[v].n - 1];
                a.count[i] += delta;
                if constexpr (with_sum) {
                    if (adding) links[a.link].sum[i] += k;
                    else links[a.link].sum[i] -= k;
                }
            }
            v = t;
        }
        if (adding && pages[v].n == B) {
            int r = make_page(pages[v].link >= 0);
            balance(v, r, B / 2);
            int l = make_page(true);
            swap(pages[root], pages[l]);
            pages[root].n = 2;
            set_child(root, 0, l);
            set_child(root, 1, r);
        } else if (!adding && pages[v].n == 1 && pages[v].link >= 0) {
            int c = links[pages[v].link].child[0];
            swap(pages[root], pages[c]);
            recycle(c);
        }
    }

    template<bool adding>
    bool change(const T& x) {
        if (pages.empty()) {
            if (!adding) return false;
            pages.emplace_back();
        }
        Step path[max_height()];
        int h = 0, v = root;
        bool bounded = false;
        while (pages[v].link >= 0) {
            auto& p = pages[v];
            int i = lower(p, x, p.n - 1);
            bounded |= i + 1 < p.n;
            path[h++] = {v, i};
            v = links[p.link].child[i];
        }
        auto& leaf = pages[v];
        int at = lower(leaf, x, leaf.n - bounded);
        bool found = at < leaf.n && !comp(x, value(leaf.keys[at]));
        constexpr int delta = adding ? 1 : -1;
        if (!adding && !found) return false;
        if (adding && !found) {
            transfer(leaf, at, leaf, at + 1, leaf.n - at);
            ++leaf.n;
            leaf.keys[at] = store(x);
            leaf.count[at] = 0;
        }
        Sum k(0);
        if constexpr (with_sum) {
            k = Sum(value(leaf.keys[at]));
            if (adding) total += k;
            else total -= k;
        }
        length += delta;
        leaf.count[at] += delta;
        if (!adding && leaf.count[at] == 0) {
            if constexpr (!inline_key) unused.push_back(leaf.keys[at]);
            transfer(leaf, at + 1, leaf, at, leaf.n - at - 1);
            --leaf.n;
        }
        if (h || (adding && leaf.n == B)) propagate<adding>(path, v, h, k);
        return true;
    }

    template<bool rank>
    int query(const T& x) const {
        if (!length) return 0;
        const Page* p = pages.data();
        int res = 0;
        bool bounded = false;
        while (p->link >= 0) {
            int i = 0;
            if constexpr (scan) {
                for (int j = 0; j + 1 < p->n; ++j) {
                    int before = comp(p->keys[j], x);
                    i += before;
                    if constexpr (rank) res += p->count[j] * before;
                }
            } else {
                i = lower(*p, x, p->n - 1);
                if constexpr (rank) for (int j = 0; j < i; ++j) res += p->count[j];
            }
            bounded |= i + 1 < p->n;
            p = &pages[links[p->link].child[i]];
        }
        if constexpr (scan) {
            int i = 0;
            while (i < p->n && comp(p->keys[i], x)) {
                if constexpr (rank) res += p->count[i];
                ++i;
            }
            if constexpr (rank) return res;
            return i < p->n && !comp(x, p->keys[i]) ? p->count[i] : 0;
        }
        int i = lower(*p, x, p->n - bounded);
        if constexpr (!rank) return i < p->n && !comp(x, value(p->keys[i])) ? p->count[i] : 0;
        for (int j = 0; j < i; ++j) res += p->count[j];
        return res;
    }

public:
    explicit OrderStatisticTree(Compare cmp = Compare()) : comp(cmp) {}

    explicit OrderStatisticTree(vector<T> a, Compare cmp = Compare()) : comp(cmp) {
        if (a.empty()) return;
        if (!is_sorted(a.begin(), a.end(), comp)) stable_sort(a.begin(), a.end(), comp);
        length = a.size();
        int distinct = 1;
        for (int i = 1; i < length; ++i) distinct += comp(a[i - 1], a[i]);
        reserve(distinct);
        pages.emplace_back();
        vector<int> level{make_page(false)};
        for (int i = 0; i < length; ) {
            int j = i + 1;
            while (j < length && !comp(a[i], a[j])) ++j;
            if (pages[level.back()].n == B - 1) level.push_back(make_page(false));
            auto& leaf = pages[level.back()];
            int n = leaf.n++;
            leaf.count[n] = j - i;
            if constexpr (with_sum) total += Sum(a[i]) * (j - i);
            if constexpr (inline_key) leaf.keys[n] = a[i];
            else {
                leaf.keys[n] = keys.size();
                keys.push_back(move(a[i]));
            }
            i = j;
        }
        while (level.size() > 1) {
            int count = level.size();
            if (pages[level.back()].n < B / 2) balance(level[count - 2], level.back(), B / 2);
            vector<int> top;
            for (int c : level) {
                if (top.empty() || pages[top.back()].n == B - 1) top.push_back(make_page(true));
                int v = top.back();
                set_child(v, pages[v].n++, c);
            }
            level.swap(top);
        }
        pages[root] = pages.back();
        pages.pop_back();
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
        pages.reserve(slots + slots / (min_degree - 1) + 2);
        links.reserve(slots / (min_degree - 1) + 1);
        if constexpr (!inline_key) keys.reserve(capacity);
    }

    int size() const { return length; }
    bool empty() const { return length == 0; }
    void insert(const T& x) { change<true>(x); }
    bool erase_one(const T& x) { return change<false>(x); }

    int count(const T& x) const { return query<false>(x); }
    bool contains(const T& x) const { return query<false>(x) != 0; }
    int order_of_key(const T& x) const { return query<true>(x); }

    T find_by_order(int k) const {
        assert(0 <= k && k < size());
        const Page* p = pages.data();
        while (p->link >= 0) {
            int i = 0;
            while (k >= p->count[i]) k -= p->count[i++];
            p = &pages[links[p->link].child[i]];
        }
        int i = 0, s = p->count[0];
        while (s <= k) s += p->count[++i];
        return value(p->keys[i]);
    }

    template<class S = SumT>
    EnabledSum<S> total_sum() const { return total; }

    template<class S = SumT>
    EnabledSum<S> sum_k(int k) const {
        if (k <= 0) return S(0);
        if (k >= size()) return total;
        S res(0);
        int v = root;
        while (pages[v].link >= 0) {
            if (!k) return res;
            auto& p = pages[v];
            auto& l = links[p.link];
            int i = 0;
            while (k >= p.count[i]) {
                k -= p.count[i];
                res += l.sum[i++];
            }
            v = l.child[i];
        }
        auto& leaf = pages[v];
        for (int i = 0; k > 0; ++i) {
            int take = min(k, leaf.count[i]);
            res += S(value(leaf.keys[i])) * take;
            k -= take;
        }
        return res;
    }
};

#endif

/**
 * @brief 順序木(Order Statistic Tree)
 */
