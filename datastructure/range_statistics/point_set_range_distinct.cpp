#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_POINT_SET_RANGE_DISTINCT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_POINT_SET_RANGE_DISTINCT_CPP

#include "../segmenttree/binaryindexedtree.cpp"
#include "../ordered_set/order_statistic_tree.cpp"

template<class T>
class PointSetRangeDistinct {
    vector<T> values;
    map<T, std::set<int>> positions;
    vector<int> previous, successor;
    static constexpr int block = 512;
    vector<OrderStatisticTree<int>> sparse;
    vector<BIT<int>> dense;

    static int bucket(int p) {
        return p < 0 ? 0 : p / block + 1;
    }

    void change(int i, int p) {
        int old = previous[i];
        if (old == p) return;
        previous[i] = p;
        if (old >= 0 && successor[old] == i) successor[old] = values.size();
        if (p >= 0) successor[p] = i;
        if (bucket(old) == bucket(p)) return;
        for (int j = i / block + 1; j < (int)dense.size(); j += j & -j) {
            if (dense[j].size()) {
                dense[j].add(bucket(old), -1);
                dense[j].add(bucket(p), 1);
            } else {
                sparse[j].erase_one(bucket(old));
                sparse[j].insert(bucket(p));
            }
        }
    }

public:
    explicit PointSetRangeDistinct(const vector<T>& a)
        : values(a), previous(a.size(), -1), successor(a.size(), a.size()),
          sparse(a.size() / block + 1), dense(sparse.size()) {
        int n = a.size();
        for (int i = 0; i < n; ++i) {
            auto& indices = positions[a[i]];
            if (!indices.empty()) previous[i] = *indices.rbegin();
            if (previous[i] >= 0) successor[previous[i]] = i;
            indices.insert(indices.end(), i);
        }
        for (int j = 1; j < (int)dense.size(); ++j) {
            auto end = previous.begin() + j * block;
            int len = block * (j & -j);
            if (j <= len) {
                vector<int> freq(j + 1);
                for (auto it = end - len; it != end; ++it) ++freq[bucket(*it)];
                dense[j] = BIT<int>(freq);
            } else {
                vector<int> keys(end - len, end);
                for (int& p : keys) p = bucket(p);
                sparse[j] = OrderStatisticTree<int>(move(keys));
            }
        }
    }

    void set(int i, const T& x) {
        assert(0 <= i && i < (int)values.size());
        auto old = positions.find(values[i]);
        auto target = positions.try_emplace(x).first;
        if (old == target) return;
        auto& from = old->second;
        auto next_old = from.erase(from.find(i));
        if (next_old != from.end()) change(*next_old, previous[i]);
        if (from.empty()) positions.erase(old);

        auto& to = target->second;
        auto it = to.insert(i).first;
        change(i, it == to.begin() ? -1 : *prev(it));
        if (++it != to.end()) change(*it, i);
        values[i] = x;
    }

    int count(int l, int r) const {
        assert(0 <= l && l <= r && r <= (int)values.size());
        int result = 0;
        while (r > l && r % block) result += previous[--r] < l;
        if (r == l) return result;
        result -= l;
        for (int i = l - l % block; i < l; ++i) result += successor[i] < r;
        int k = l / block + 1;
        for (r /= block; r > 0; r -= r & -r) {
            if (r < k) {
                result += r * block;
                break;
            }
            if (dense[r].size()) result += dense[r].sum(k);
            else result += sparse[r].order_of_key(k);
        }
        return result;
    }
};

#endif

/**
 * @brief 配列の点更新・区間内の種類数
 */
