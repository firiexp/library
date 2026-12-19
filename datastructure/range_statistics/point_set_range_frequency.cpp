#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_POINT_SET_RANGE_FREQUENCY_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_POINT_SET_RANGE_FREQUENCY_CPP

#include "../ordered_set/order_statistic_tree.cpp"

template<class T>
class PointSetRangeFrequency {
    vector<T> values_;
    static constexpr bool pooled = is_integral_v<T> && !is_same_v<T, bool>;

    struct Node {
        int child[2] = {-1, -1};
        int size = 1;
        uint32_t priority;
    };

    vector<Node> nodes_;
    vector<int> roots_;
    uint64_t seed_ = chrono::steady_clock::now().time_since_epoch().count();

    size_t slot(T x) const {
        uint64_t z = uint64_t(x) + seed_;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return (z ^ (z >> 31)) & (roots_.size() - 1);
    }

    size_t find_slot(T x) const {
        size_t i = slot(x);
        while (roots_[i] != -1 && values_[roots_[i]] != x) i = (i + 1) & (roots_.size() - 1);
        return i;
    }

    void close_gap(size_t i) {
        size_t mask = roots_.size() - 1;
        for (size_t j = (i + 1) & mask; roots_[j] != -1; j = (j + 1) & mask) {
            size_t start = slot(values_[roots_[j]]);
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
            mt19937 rng(seed_);
            for (int i = 0; i < size(); ++i) {
                nodes_[i].priority = rng();
                insert(roots_[find_slot(values_[i])], i);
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
            size_t i = find_slot(values_[p]);
            erase(roots_[i], p);
            if (roots_[i] == -1) close_gap(i);
            values_[p] = x;
            insert(roots_[find_slot(x)], p);
        } else {
            positions_.erase_one({values_[p], p});
            values_[p] = x;
            positions_.insert({values_[p], p});
        }
    }

    int freq(int l, int r, const T& x) const {
        assert(0 <= l && l <= r && r <= size());
        if constexpr (pooled) {
            int t = roots_[find_slot(x)];
            if (t == -1) return 0;
            if (nodes_[t].size == size()) return r - l;
            if (nodes_[t].size <= 2) {
                int result = l <= t && t < r;
                int u = max(nodes_[t].child[0], nodes_[t].child[1]);
                return result + (l <= u && u < r);
            }
            return rank(t, r) - rank(t, l);
        }
        return positions_.order_of_key({x, r}) - positions_.order_of_key({x, l});
    }
};

#endif

/**
 * @brief 点更新・区間頻度
 */
