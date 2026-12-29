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
        if (!join_left) runs.emplace_hint(after, l, std::move_if_noexcept(value));
    }

    void assign(long long l, long long r, T value) {
        assign(l, r, std::move_if_noexcept(value), [](long long, long long, const T &) {});
    }
};

template<class T>
class Blocks {
    using Index = long long;
    static constexpr int capacity = 64, fan = 32;

    static int find(const Index *key, int size, Index x) {
        assert(0 < size && key[0] <= x);
        if (x >= key[size - 1]) return size - 1;
        Index delta = x - key[0];
        if (delta < size && key[delta] == x) return int(delta);
        if (x < key[1]) return 0;
        if (x == key[1]) return 1;
        int i = 1;
        for (int len = size - 1; len > 1; len -= len / 2) {
            int j = i + len / 2;
            if (key[j] <= x) i = j;
        }
        return i;
    }

    struct Block {
        int used = 0;
        Index key[capacity + 2]{};
        T value[capacity + 2];

        template<size_t... I>
        Block(const T &v, index_sequence<I...>) : value{(void(I), v)...} {}
        explicit Block(const T &v) : Block(v, make_index_sequence<capacity + 2>{}) {}

        void append(Index x, T v) {
            assert(used < capacity + 2);
            key[used] = x;
            value[used++] = v;
        }

        void add_tail(const Block &src, int from) {
            int n = src.used - from;
            assert(0 <= from && from <= src.used && used + n <= capacity + 2);
            copy_n(src.key + from, n, key + used);
            copy_n(src.value + from, n, value + used);
            used += n;
        }

        void move_suffix(int from, int to) {
            if (from == to) return;
            int n = used - from;
            assert(0 <= from && from <= used && n + to <= capacity + 2);
            if (n) {
                memmove(key + to, key + from, n * sizeof(Index));
                memmove(value + to, value + from, n * sizeof(T));
            }
            used = to + n;
        }
    };

    struct Page {
        int used = 0;
        Index key[fan]{};
        unique_ptr<Block> ptr[fan];

        Page() = default;
        Page(const Page &o) : used(o.used) {
            copy_n(o.key, used, key);
            for (int i = 0; i < used; ++i) ptr[i] = make_unique<Block>(*o.ptr[i]);
        }
        Page &operator=(Page &&) = default;
        Page &operator=(const Page &o) { return *this = Page(o); }

        Block &insert(int i, Index x, const T &v) {
            assert(0 <= i && i <= used && used < fan);
            copy_backward(key + i, key + used, key + used + 1);
            move_backward(ptr + i, ptr + used, ptr + used + 1);
            key[i] = x;
            ptr[i] = make_unique<Block>(v);
            ++used;
            return *ptr[i];
        }
    };

    using Tree = map<Index, Page>;
    using Iterator = typename Tree::iterator;
    unique_ptr<Tree> table;
    Index n, count = 0;
    optional<T> single;
    struct Entry {
        Index key;
        T value;
    };
    vector<Entry> flat;

    int small_find(Index x) const {
        if (x >= flat.back().key) return int(flat.size()) - 1;
        if (x < flat[1].key) return 0;
        int i = 1;
        for (int len = int(flat.size()) - 1; len > 1; len -= len / 2) {
            int j = i + len / 2;
            if (flat[j].key <= x) i = j;
        }
        return i;
    }

    template<class Callback>
    void small_assign(Index l, Index r, T value, Callback &callback) {
        int i = small_find(l), j = i;
        Index pos = l, end;
        do {
            end = j + 1 == int(flat.size()) ? n : flat[j + 1].key;
            callback(as_const(pos), min(r, end), as_const(flat[j].value));
            pos = end;
            ++j;
        } while (pos < r);
        T old = flat[j - 1].value;
        if (i + 1 == j && old == value) {
            if (flat[i].key == l) flat[i].value = value;
            return;
        }
        int prefix = i + (l > flat[i].key);
        bool join = prefix && flat[prefix - 1].value == value;
        bool restore = end > r && !(old == value);
        if (end == r && j < int(flat.size()) && flat[j].value == value) ++j;
        int kept = prefix + !join + restore;
        if (kept < j) flat.erase(flat.begin() + kept, flat.begin() + j);
        else if (kept > j) flat.insert(flat.begin() + j, kept - j, Entry{l, value});
        if (!join) flat[prefix++] = {l, value};
        if (restore) flat[prefix] = {r, old};
        count = flat.size();
        if (count == 1) {
            *single = flat[0].value;
            flat.clear();
        } else if (count >= capacity - 1) promote();
    }

    Block &promote() {
        auto &b = append(0);
        for (const auto &[k, v] : flat) b.append(k, v);
        vector<Entry>().swap(flat);
        return b;
    }

    template<class It>
    struct Cursor {
        It page;
        int id;
        auto &block() const {
            if constexpr (is_same_v<It, Iterator>) return *page->second.ptr[id];
            else return as_const(*page->second.ptr[id]);
        }
        Cursor after() const {
            if (id + 1 < page->second.used) return {page, id + 1};
            return {next(page), 0};
        }
        Cursor before() const {
            if (id) return {page, id - 1};
            auto p = prev(page);
            return {p, p->second.used - 1};
        }
        bool operator==(const Cursor &o) const { return page == o.page && id == o.id; }
    };

    template<class Map>
    static auto locate(Map &tree, Index x) {
        auto p = tree.begin();
        if (tree.size() > 1 && x > p->second.key[p->second.used - 1]) {
            p = prev(tree.end());
            if (x < p->first) p = prev(tree.upper_bound(x));
        }
        int i = find(p->second.key, p->second.used, x);
        return Cursor<decltype(p)>{p, i};
    }

    template<class It>
    Index right(Cursor<It> cur, int i) const {
        const auto &block = cur.block();
        if (i + 1 < block.used) return block.key[i + 1];
        auto u = cur.after();
        return u.page == table->end() ? n : u.page->second.key[u.id];
    }

    Block &append(Index x) {
        if (!table) table = make_unique<Tree>();
        auto &tree = *table;
        if (tree.empty() || tree.rbegin()->second.used == fan) tree.try_emplace(tree.end(), x);
        Page &page = tree.rbegin()->second;
        return page.insert(page.used, x, *single);
    }

    void refresh(Iterator it) {
        auto &tree = *table;
        if (!it->second.used) {
            tree.erase(it);
        } else if (it->first != it->second.key[0]) {
            auto hint = next(it);
            auto node = tree.extract(it);
            node.key() = node.mapped().key[0];
            tree.insert(hint, std::move(node));
        }
    }

    void erase(Cursor<Iterator> cur) {
        auto &page = cur.page->second;
        int i = cur.id;
        assert(0 <= i && i < page.used);
        copy(page.key + i + 1, page.key + page.used, page.key + i);
        std::move(page.ptr + i + 1, page.ptr + page.used, page.ptr + i);
        page.ptr[--page.used].reset();
        if (!i) refresh(cur.page);
    }

    void finish(Cursor<Iterator> cur) {
        auto &tree = *table;
        auto &page = cur.page->second;
        auto &b = cur.block();
        if (!b.used) return erase(cur);
        if (b.key[0] != page.key[cur.id]) {
            assert(cur.id || cur.page != tree.begin());
            auto p = cur.before();
            auto &before = p.block();
            if (before.used + b.used <= capacity) {
                before.add_tail(b, 0);
                return erase(cur);
            }
            page.key[cur.id] = b.key[0];
        }
        if (b.used > capacity) {
            auto *dest = &page;
            int i = cur.id + 1;
            if (page.used == fan) {
                auto &tail = tree.try_emplace(next(cur.page), page.key[fan / 2])->second;
                page.used = tail.used = fan / 2;
                copy_n(page.key + page.used, tail.used, tail.key);
                std::move(page.ptr + page.used, page.ptr + fan, tail.ptr);
                if (i > page.used) {
                    i -= page.used;
                    dest = &tail;
                }
            }
            int mid = capacity / 2;
            auto &tail = dest->insert(i, b.key[mid], b.value[mid]);
            tail.add_tail(b, mid);
            b.used = mid;
        }
        if (!cur.id) refresh(cur.page);
    }

public:
    struct Interval {
        Index l, r;
        T value;
    };

    Blocks(Blocks &&) = default;
    Blocks(const Blocks &o) : table(o.table ? make_unique<Tree>(*o.table) : nullptr), n(o.n),
                              count(o.count), single(o.single), flat(o.flat) {}
    Blocks &operator=(Blocks &&) = default;
    Blocks &operator=(const Blocks &o) { return *this = Blocks(o); }

    Blocks(Index n, const T &value) : n(n), count(n > 0), single(value) {
        assert(n >= 0);
    }

    explicit Blocks(const vector<T> &values) : n(values.size()) {
        if (n == 0) return;
        single.emplace(values[0]);
        count = 1;
        Index i = 1;
        for (; i < n; ++i) {
            if (values[i - 1] == values[i]) continue;
            if (count == 1) flat.push_back({0, *single});
            flat.push_back({i, values[i]});
            if (++count == capacity - 1) break;
        }
        if (i == n) return;
        auto *block = &promote();
        for (++i; i < n; ++i) {
            if (values[i - 1] == values[i]) continue;
            if (block->used == capacity) block = &append(i);
            block->append(i, values[i]);
            ++count;
        }
    }

    Index size() const { return count; }
    bool contains(Index x) const { return 0 <= x && x < n; }

    T get(Index x) const {
        assert(contains(x));
        if (!table) return flat.empty() ? *single : flat[small_find(x)].value;
        auto cur = locate(as_const(*table), x);
        const auto &b = cur.block();
        return b.value[find(b.key, b.used, x)];
    }

    Interval find_interval(Index x) const {
        assert(contains(x));
        if (!table) {
            if (flat.empty()) return {0, n, *single};
            int i = small_find(x);
            return {flat[i].key, i + 1 < int(flat.size()) ? flat[i + 1].key : n, flat[i].value};
        }
        auto cur = locate(as_const(*table), x);
        const auto &b = cur.block();
        int i = find(b.key, b.used, x);
        return {b.key[i], right(cur, i), b.value[i]};
    }

    template<class Callback>
    void for_each_interval(Index l, Index r, Callback callback) const {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return;
        if (!table) {
            if (flat.empty()) {
                callback(l, r, *single);
                return;
            }
            for (int i = small_find(l); l < r; ++i) {
                Index end = i + 1 < int(flat.size()) ? min(r, flat[i + 1].key) : r;
                callback(l, end, flat[i].value);
                l = end;
            }
            return;
        }
        const auto &tree = *table;
        auto cur = locate(tree, l);
        int i = find(cur.block().key, cur.block().used, l);
        while (l < r) {
            const auto &b = cur.block();
            Index end = min(r, right(cur, i));
            callback(l, end, b.value[i]);
            l = end;
            if (++i == b.used) cur = cur.after(), i = 0;
        }
    }

private:
    template<class Callback>
    void assign_large(Index l, Index r, T value, Callback &callback) {
        auto first = locate(*table, l), last = first;
        auto &b = first.block();
        int i = find(b.key, b.used, l), j = i;
        Index pos = l, end, removed = 0;
        while (true) {
            end = right(last, j);
            callback(as_const(pos), min(end, r), as_const(last.block().value[j]));
            ++removed;
            if (end >= r) break;
            pos = end;
            if (++j == last.block().used) last = last.after(), j = 0;
        }
        if (first == last && i == j && b.value[i] == value) {
            if (b.key[i] == l) b.value[i] = value;
            return;
        }

        int prefix = i + (b.key[i] < l);
        bool join = prefix && b.value[prefix - 1] == value;
        if (!prefix && l > 0) {
            auto p = first.before();
            const auto &before = p.block();
            join = before.value[before.used - 1] == value;
        }
        T old = last.block().value[j++];
        bool restore = end > r && !(old == value);
        if (end == r && r < n) {
            if (j < last.block().used) {
                if (last.block().value[j] == value) ++j, ++removed;
            } else if (last.after().block().value[0] == value) {
                last = last.after();
                j = 1;
                ++removed;
            }
        }

        int kept = prefix + !join + restore;
        count += (kept - i) - removed;
        if (first == last) {
            b.move_suffix(j, kept);
        } else {
            b.used = kept;
            auto &tail = last.block();
            auto it = last.before();
            if (kept + tail.used - j <= capacity + 2) {
                b.add_tail(tail, j);
                erase(last);
            } else {
                tail.move_suffix(j, 0);
                last.page->second.key[last.id] = tail.key[0];
                if (!last.id) refresh(last.page);
            }
            while (!(it == first)) {
                auto cur = it;
                it = it.before();
                erase(cur);
            }
        }
        if (!join) {
            b.key[prefix] = l;
            b.value[prefix++] = value;
        }
        if (restore) {
            b.key[prefix] = r;
            b.value[prefix] = old;
        }
        finish(first);
        if (count == 1) {
            *single = table->begin()->second.ptr[0]->value[0];
            table.reset();
        }
    }

public:
    template<class Callback>
    void assign(Index l, Index r, T value, Callback callback) {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return;
        if (count == 1) {
            callback(as_const(l), as_const(r), as_const(*single));
            if ((l == 0 && r == n) || *single == value) {
                if (l == 0) *single = value;
                return;
            }
            flat.reserve(4);
            if (l > 0) flat.push_back({0, *single});
            flat.push_back({l, value});
            if (r < n) flat.push_back({r, *single});
            count = flat.size();
            return;
        }

        if (!table) return small_assign(l, r, value, callback);
        assign_large(l, r, value, callback);
    }

    void assign(Index l, Index r, T value) {
        assign(l, r, value, [](Index, Index, const T &) {});
    }
};

template<class T>
using Storage = conditional_t<is_trivially_copyable_v<T> && is_trivially_copy_assignable_v<T> &&
                             is_trivially_copy_constructible_v<T> && sizeof(T) <= 16 &&
                             is_same_v<T, remove_cv_t<T>>, Blocks<T>, Runs<T>>;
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
