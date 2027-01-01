#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_POINT_SET_RANGE_FREQUENCY_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_POINT_SET_RANGE_FREQUENCY_CPP

#include "../ordered_set/order_statistic_tree.cpp"
#include "../segmenttree/binaryindexedtree.cpp"

template<class T>
class PointSetRangeFrequency {
    vector<T> values_;
    static constexpr bool pooled = is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8;
    static constexpr int small = 6, limit = 2048;

    struct Dense {
        vector<uint64_t> words;
        BIT<int> sums;
        int total;

        Dense(int n, const vector<int>& ps) : words(n / 64 + 1), total(ps.size()) {
            vector<int> a(words.size());
            for (int p : ps) {
                words[p >> 6] |= uint64_t(1) << (p & 63);
                ++a[p >> 6];
            }
            sums = BIT<int>(a);
        }

        void add(int p, int delta) {
            words[p >> 6] ^= uint64_t(1) << (p & 63);
            sums.add(p >> 6, delta);
            total += delta;
        }

        int partial(int p) const {
            uint64_t x = words[p >> 6] & ((uint64_t(1) << (p & 63)) - 1);
            x -= (x >> 1) & 0x5555555555555555ULL;
            x = (x & 0x3333333333333333ULL) + ((x >> 2) & 0x3333333333333333ULL);
            x = (x + (x >> 4)) & 0x0f0f0f0f0f0f0f0fULL;
            return (x * 0x0101010101010101ULL) >> 56;
        }

        int freq(int l, int r) const {
            return sums.sum(l >> 6, r >> 6) + partial(r) - partial(l);
        }
    };

    struct Group {
        T key;
        int dense = -1, tree_size = 0;
        vector<int> ps;

        int rank(int p) const {
            int k = 0;
            for (int n = ps.size(); n; n >>= 1) {
                int step = n - (n >> 1);
                if (ps[k + step - 1] < p) k += step;
            }
            return k;
        }
    };

    vector<Dense> dense_;
    vector<Group> groups_;
    vector<int> free_, next_, roots_;
    int shift_ = 63;
    size_t threshold_ = 0, max_dense_ = 0;
    static uint64_t make_salt() {
        uint64_t z = uint64_t(chrono::steady_clock::now().time_since_epoch().count()) + 0x9e3779b97f4a7c15ULL;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return (z ^ (z >> 31)) | 1;
    }

    uint64_t salt_ = make_salt();
    OrderStatisticTree<pair<T, int>> positions_;

    T key(int t) const { return t >= 0 ? values_[t] : groups_[-2 - t].key; }

    size_t slot(T x) const {
        uint64_t u = uint64_t(x);
        return ((u ^ (u >> 32)) * salt_) >> shift_;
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

    void promote(Group& g) {
        if (g.ps.size() >= threshold_ && dense_.size() < max_dense_) {
            g.dense = dense_.size();
            dense_.emplace_back(size(), g.ps);
        } else if (g.ps.size() > limit) {
            g.tree_size = g.ps.size();
            for (int p : g.ps) positions_.insert({g.key, p});
        } else return;
        vector<int>().swap(g.ps);
    }

    template<bool build>
    void add(int p) {
        int& t = roots_[find_slot(values_[p])];
        if (t >= -1) {
            next_[p] = t;
            t = p;
            int k = 1;
            for (int i = next_[p]; i != -1; i = next_[i]) ++k;
            if (k <= small) return;
            int id = groups_.size();
            if (free_.empty()) groups_.emplace_back();
            else {
                id = free_.back();
                free_.pop_back();
            }
            auto& g = groups_[id];
            g.key = values_[p];
            g.ps.resize(k);
            for (int i = t; i != -1; i = next_[i]) g.ps[--k] = i;
            if constexpr (!build) sort(g.ps.begin(), g.ps.end());
            t = -2 - id;
            return;
        }
        auto& g = groups_[-2 - t];
        if constexpr (build) g.ps.push_back(p);
        else if (g.dense >= 0) dense_[g.dense].add(p, 1);
        else if (g.tree_size > 0) {
            positions_.insert({g.key, p});
            if (size_t(++g.tree_size) >= threshold_ && dense_.size() < max_dense_) {
                int base = positions_.order_of_key({g.key, 0});
                vector<int> ps;
                ps.reserve(g.tree_size);
                for (int i = 0; i < g.tree_size; ++i) ps.push_back(positions_.find_by_order(base + i).second);
                for (int q : ps) positions_.erase_one({g.key, q});
                g.dense = dense_.size();
                dense_.emplace_back(size(), ps);
                g.tree_size = 0;
            }
        } else {
            g.ps.insert(g.ps.begin() + g.rank(p), p);
            promote(g);
        }
    }

    void erase(int p) {
        size_t i = find_slot(values_[p]);
        int& t = roots_[i];
        if (t >= 0) {
            int* a = &t;
            while (*a != p) a = &next_[*a];
            *a = next_[p];
        } else {
            auto& g = groups_[-2 - t];
            if (g.dense >= 0) {
                dense_[g.dense].add(p, -1);
                return;
            }
            if (g.tree_size) {
                positions_.erase_one({g.key, p});
                if (--g.tree_size) return;
            } else {
                g.ps.erase(g.ps.begin() + g.rank(p));
                if (g.ps.size() > small / 2) {
                    if (g.ps.capacity() > 4 * g.ps.size()) g.ps.shrink_to_fit();
                    return;
                }
            }
            free_.push_back(-2 - t);
            t = -1;
            for (int q : g.ps) {
                next_[q] = t;
                t = q;
            }
            vector<int>().swap(g.ps);
        }
        if (t == -1) close_gap(i);
    }

    int tree_freq(int l, int r, const T& x) const {
        return positions_.order_of_key({x, r}) - positions_.order_of_key({x, l});
    }

    int group_freq(int l, int r, const Group& g) const {
        if (g.dense >= 0) {
            const auto& d = dense_[g.dense];
            return d.total == size() ? r - l : d.freq(l, r);
        }
        if (g.tree_size) return tree_freq(l, r, g.key);
        return g.rank(r) - g.rank(l);
    }

    static vector<pair<T, int>> keys(const vector<T>& values) {
        vector<pair<T, int>> result;
        result.reserve(values.size());
        for (int i = 0; i < (int)values.size(); ++i) result.emplace_back(values[i], i);
        return result;
    }

public:
    explicit PointSetRangeFrequency(vector<T> values)
        : values_(std::move(values)), positions_(pooled ? vector<pair<T, int>>() : keys(values_)) {
        if constexpr (pooled) {
            assert(values_.size() <= size_t(numeric_limits<int>::max()));
            size_t capacity = 2;
            if (values_.size() > roots_.max_size() / 2) throw length_error("PointSetRangeFrequency");
            while (capacity < 2 * values_.size()) {
                capacity *= 2;
                --shift_;
            }
            roots_.assign(capacity, -1);
            next_.resize(size());
            for (int i = 0; i < size(); ++i) add<true>(i);
            threshold_ = max(32, (size() - 1) / 128 + 1);
            max_dense_ = size() / threshold_;
            for (auto& g : groups_) promote(g);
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
            erase(p);
            values_[p] = x;
            add<false>(p);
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
            if (!dense_.empty() && dense_[0].total == size()) return values_[l] == x ? r - l : 0;
            int t = roots_[find_slot(x)];
            if (t >= -1) {
                int result = 0;
                for (; t != -1; t = next_[t]) result += l <= t && t < r;
                return result;
            }
            return group_freq(l, r, groups_[-2 - t]);
        } else return tree_freq(l, r, x);
    }
};

#endif

/**
 * @brief 点更新・区間頻度
 */
