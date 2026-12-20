#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_POINT_SET_RANGE_FREQUENCY_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_POINT_SET_RANGE_FREQUENCY_CPP

#include "../ordered_set/order_statistic_tree.cpp"
#include "../segmenttree/binaryindexedtree.cpp"

template<class T>
class PointSetRangeFrequency {
    vector<T> values_;
    static constexpr bool pooled = is_integral_v<T> && !is_same_v<T, bool>;

    struct Node {
        int child[2] = {-1, -1};
        int size = 1;
        uint32_t priority;
    };

    struct Frequent {
        T key;
        vector<uint64_t> words;
        BIT<int> sums;
        int total = 0;

        Frequent(T x, int n) : key(x), words(n / 64 + 1), sums(n / 64 + 1) {}

        void add(int p, int delta) {
            words[p >> 6] ^= uint64_t(1) << (p & 63);
            sums.add(p >> 6, delta);
            total += delta;
        }

        int rank(int p) const {
            uint64_t mask = (uint64_t(1) << (p & 63)) - 1;
            return sums.sum(p >> 6) + __builtin_popcountll(words[p >> 6] & mask);
        }
    };

    vector<Frequent> frequent_;
    vector<Node> nodes_;
    vector<int> roots_;
    uint64_t seed_ = chrono::steady_clock::now().time_since_epoch().count();
    uint64_t multiplier_ = mix(0) | 1;

    T key(int t) const {
        return t >= 0 ? values_[t] : frequent_[-2 - t].key;
    }

    void collect(int t, Frequent& f) {
        if (t == -1) return;
        collect(nodes_[t].child[0], f);
        collect(nodes_[t].child[1], f);
        f.add(t, 1);
        nodes_[t].child[0] = nodes_[t].child[1] = -1;
        nodes_[t].size = 1;
    }

    uint64_t mix(uint64_t x) const {
        uint64_t z = x + seed_;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }

    size_t slot(T x) const {
        __uint128_t h = __uint128_t(uint64_t(x) ^ seed_) * multiplier_;
        return (uint64_t(h) ^ uint64_t(h >> 64)) & (roots_.size() - 1);
    }

    size_t find_slot(T x) const {
        size_t i = slot(x);
        while (roots_[i] != -1 && key(roots_[i]) != x) i = (i + 1) & (roots_.size() - 1);
        return i;
    }

    void close_gap(size_t i) {
        size_t mask = roots_.size() - 1;
        for (size_t j = (i + 1) & mask; roots_[j] != -1; j = (j + 1) & mask) {
            size_t start = slot(key(roots_[j]));
            if (((i - start) & mask) < ((j - start) & mask)) {
                roots_[i] = roots_[j];
                roots_[j] = -1;
                i = j;
            }
        }
    }

    int count(int t) const { return t == -1 ? 0 : nodes_[t].size; }

    void pull(int t) {
        nodes_[t].size = 1 + count(nodes_[t].child[0]) + count(nodes_[t].child[1]);
    }

    void rotate(int& t, int side) {
        int u = nodes_[t].child[side];
        nodes_[t].child[side] = nodes_[u].child[!side];
        nodes_[u].child[!side] = t;
        pull(t);
        pull(u);
        t = u;
    }

    void append(int& t, int p) {
        if (t == -1 || nodes_[p].priority > nodes_[t].priority) {
            nodes_[p].child[0] = t;
            nodes_[p].size = count(t) + 1;
            t = p;
            return;
        }
        ++nodes_[t].size;
        append(nodes_[t].child[1], p);
    }

    void insert(int& t, int p) {
        if (t == -1) {
            t = p;
            return;
        }
        int side = p > t;
        int& u = nodes_[t].child[side];
        insert(u, p);
        if (nodes_[u].priority > nodes_[t].priority) rotate(t, side);
        else ++nodes_[t].size;
    }

    void erase(int& t, int p) {
        if (t == p) {
            auto& c = nodes_[t].child;
            if (c[0] == -1 || c[1] == -1) {
                t = max(c[0], c[1]);
                c[0] = c[1] = -1;
                nodes_[p].size = 1;
                return;
            }
            rotate(t, nodes_[c[0]].priority < nodes_[c[1]].priority);
        }
        erase(nodes_[t].child[p > t], p);
        --nodes_[t].size;
    }

    int rank(int t, int x) const {
        int result = 0;
        while (t != -1) {
            int side = t < x;
            if (side) result += count(nodes_[t].child[0]) + 1;
            t = nodes_[t].child[side];
        }
        return result;
    }

    void replace(int p, const T& x) {
        size_t i = find_slot(values_[p]);
        int& old = roots_[i];
        if (old < -1) frequent_[-2 - old].add(p, -1);
        else {
            erase(old, p);
            if (old == -1) close_gap(i);
        }
        values_[p] = x;
        int& next = roots_[find_slot(x)];
        if (next < -1) frequent_[-2 - next].add(p, 1);
        else insert(next, p);
    }

    OrderStatisticTree<pair<T, int>> positions_;

    static vector<pair<T, int>> keys(const vector<T>& values) {
        vector<pair<T, int>> result;
        result.reserve(values.size());
        for (int i = 0; i < (int)values.size(); ++i) result.emplace_back(values[i], i);
        return result;
    }

public:
    explicit PointSetRangeFrequency(vector<T> values)
        : values_(move(values)), positions_(pooled ? vector<pair<T, int>>() : keys(values_)) {
        if constexpr (pooled) {
            size_t capacity = 1;
            while (capacity < 2 * values_.size()) capacity *= 2;
            roots_.assign(capacity, -1);
            nodes_.resize(size());
            int threshold = max(32, (size() - 1) / 128 + 1);
            for (int i = 0; i < size(); ++i) nodes_[i].priority = mix(i + 1) >> 32;
            for (int i = 0; i < size(); ++i) {
                int& t = roots_[find_slot(values_[i])];
                if (t == -1) {
                    t = i;
                } else if (t < -1) {
                    frequent_[-2 - t].add(i, 1);
                } else if (nodes_[t].size + 1 == threshold) {
                    frequent_.emplace_back(values_[i], size());
                    collect(t, frequent_.back());
                    frequent_.back().add(i, 1);
                    t = -1 - (int)frequent_.size();
                } else {
                    append(t, i);
                }
            }
        }
    }

    int size() const { return (int)values_.size(); }

    typename vector<T>::const_reference get(int p) const {
        assert(0 <= p && p < size());
        return values_[p];
    }

    void set(int p, const T& x) {
        assert(0 <= p && p < size());
        if (!(values_[p] < x) && !(x < values_[p])) return;
        if constexpr (pooled) {
            replace(p, x);
        } else {
            positions_.erase_one({values_[p], p});
            values_[p] = x;
            positions_.insert({values_[p], p});
        }
    }

    int freq(int l, int r, const T& x) const {
        assert(0 <= l && l <= r && r <= size());
        if constexpr (pooled) {
            if (r - l <= 1) return l < r && values_[l] == x;
            if (!frequent_.empty() && frequent_[0].total == size())
                return frequent_[0].key == x ? r - l : 0;
            int t = roots_[find_slot(x)];
            if (t == -1) return 0;
            if (t < -1) {
                const auto& f = frequent_[-2 - t];
                if (f.total == 0) return 0;
                return f.total == size() ? r - l : f.rank(r) - f.rank(l);
            }
            if (nodes_[t].size <= 2) {
                int result = l <= t && t < r;
                int u = max(nodes_[t].child[0], nodes_[t].child[1]);
                return result + (l <= u && u < r);
            }
            if (nodes_[t].size == size()) return r - l;
            while (t != -1 && (t < l || r <= t)) t = nodes_[t].child[t < l];
            if (t == -1) return 0;
            int a = nodes_[t].child[0], b = nodes_[t].child[1];
            return count(a) + 1 - rank(a, l) + rank(b, r);
        }
        return positions_.order_of_key({x, r}) - positions_.order_of_key({x, l});
    }
};

#endif

/**
 * @brief 点更新・区間頻度
 */
