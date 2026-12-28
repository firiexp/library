#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_SLIDINGWINDOW_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_SLIDINGWINDOW_CPP

namespace sliding_window_detail {
class Selection {
    vector<unsigned> suffix;
    size_t suffix_end = 0, split = 0, best = 0;

public:
    void shift(size_t first) {
        suffix_end -= min(first, suffix_end);
        split -= min(first, split);
        best -= min(first, best);
    }

    template<class F>
    void push(size_t l, size_t r, F better) {
        if (l == r) {
            suffix_end = l;
            split = r + 1;
        } else if (r == split) {
            if (better(r - 1, r)) ++split;
            else best = r;
        } else if (!better(best, r)) best = r;
    }

    template<class F>
    void pop(size_t l, size_t r, F better) {
        if (l == r || l < split || best >= l) return;
        suffix_end = split = r;
        if (suffix.size() < r - l) suffix.resize(r - l);
        size_t i = r - 1;
        suffix[0] = 1;
        for (size_t j = i; j != l; ) {
            --j;
            if (better(j, i)) i = j;
            suffix[r - j - 1] = r - i;
        }
    }

    template<class F>
    size_t index(size_t l, size_t r, F better) const {
        if (l >= split) return best;
        size_t i = l < suffix_end ? suffix_end - suffix[suffix_end - l - 1] : l;
        return split == r || better(i, best) ? i : best;
    }
};
}

template<class T, class F = less<T>>
class monotonic_queue {
    using Entry = pair<int, T>;
    static constexpr bool plain = is_trivially_destructible_v<T>;
    using Slot = conditional_t<plain, Entry, optional<Entry>>;
    vector<Slot> entries;
    sliding_window_detail::Selection selection;
    size_t first = 0;
    optional<int> last;
    mutable F compare;

    const Entry &at(size_t i) const {
        if constexpr (plain) return entries[i];
        else return *entries[i];
    }

    auto better() const {
        return [this](size_t i, size_t j) { return compare(at(i).second, at(j).second); };
    }

    void grow() {
        if (!first || first < entries.size() / 2) {
            size_t n = entries.size();
            size_t limit = entries.max_size();
            entries.reserve(n > limit / 4 ? limit : max<size_t>(32, 4 * n));
            return;
        }
        if constexpr (is_move_assignable_v<T>) {
            entries.erase(entries.begin(), entries.begin() + first);
        } else {
            vector<Slot> next;
            next.reserve(entries.size());
            for (size_t i = first; i < entries.size(); ++i) next.emplace_back(std::move(entries[i]));
            entries.swap(next);
        }
        selection.shift(first);
        first = 0;
    }

    void remove() {
        if constexpr (!plain) entries[first].reset();
        ++first;
    }

public:
    explicit monotonic_queue(F compare = F{}) : compare(std::move(compare)) {}

    bool empty() const { return first == entries.size(); }

    const Entry &front() const {
        assert(!empty());
        return at(selection.index(first, entries.size(), better()));
    }

    void push(int index, T value) {
        assert(!last || *last < index);
        if (entries.size() == entries.capacity()) grow();
        if constexpr (plain) entries.emplace_back(index, std::move(value));
        else entries.emplace_back(in_place, index, std::move(value));
        last = index;
        selection.push(first, entries.size() - 1, better());
    }

    void push(T value) {
        assert(!last || *last < numeric_limits<int>::max());
        push(last.value_or(-1) + 1, std::move(value));
    }

    void pop() {
        assert(!empty());
        remove();
        selection.pop(first, entries.size(), better());
    }

    void pop_until(int min_index) {
        while (!empty() && at(first).first < min_index) remove();
        selection.pop(first, entries.size(), better());
    }
};

template<class T, class F>
class sliding_window {
    vector<T> v;
    sliding_window_detail::Selection selection;
    mutable F f;

    auto better() const {
        return [this](size_t i, size_t j) { return f(v[i], v[j]); };
    }

public:
    int l = 0, r = 0;
    explicit sliding_window(vector<T> v, F f) : v(std::move(v)), f(std::move(f)) {
        assert(this->v.size() <= size_t(numeric_limits<int>::max()));
    }

    void set(vector<T> u) {
        assert(u.size() <= size_t(numeric_limits<int>::max()));
        v = std::move(u);
        selection = {};
        reset();
    }

    void reset() { l = r = 0; }

    void slideL() {
        assert(l < r);
        ++l;
        selection.pop(l, r, better());
    }

    void slideR() {
        assert(size_t(r) < v.size());
        selection.push(l, r, better());
        ++r;
    }

    int get_index() const {
        return l == r ? 0 : int(selection.index(l, r, better()));
    }

    T value() const {
        if constexpr (is_convertible_v<int, T>) {
            if (l == r) return 0;
        } else if constexpr (is_default_constructible_v<T>) {
            if (l == r) return T{};
        }
        assert(l < r);
        return v[get_index()];
    }
};

#endif

/**
 * @brief スライド最小値(最大値)
 */
