#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_POINT_SET_RANGE_DISTINCT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_POINT_SET_RANGE_DISTINCT_CPP

#include "../container/hash_map.cpp"
#include "../segmenttree/binaryindexedtree.cpp"

template<class T>
class PointSetRangeDistinct {
    static int split(int i, int j) {
        int d = i ^ j;
        for (int shift = 1; shift < numeric_limits<unsigned>::digits; shift *= 2) d |= d >> shift;
        return max(i, j) & ~(d >> 1);
    }

    struct Branch {
        int cut, child[2];
    };
    struct Counted : Branch {
        int left;
    };

    template<bool Rank>
    struct Trie {
        using Node = conditional_t<Rank, Counted, Branch>;
        vector<Node> nodes;
        int unused = 0;

        int insert(int& root, int i, int size = 1) {
            if (!root) {
                root = ~i;
                return -1;
            }
            int v = root, parent = 0, side = 0;
            while (v > 0) {
                Node &a = nodes[v];
                if (unsigned(i ^ a.cut) >= 2u * (a.cut & -a.cut)) break;
                parent = v;
                side = i >= a.cut;
                if constexpr (Rank) size = side ? size - a.left : a.left++;
                v = a.child[side];
            }
            if (v == ~i) return i;
            int j = v;
            while (j > 0) j = nodes[j].child[i >= nodes[j].cut];
            j = ~j;
            int id = unused;
            if (id) unused = nodes[id].cut;
            else {
                if (nodes.empty()) nodes.emplace_back();
                id = nodes.size();
                nodes.emplace_back();
            }
            Node &a = nodes[id];
            a.cut = split(i, j);
            int dir = i > j;
            a.child[dir] = ~i;
            a.child[dir ^ 1] = v;
            if constexpr (Rank) a.left = i < j ? 1 : size;
            if (parent) nodes[parent].child[side] = id;
            else root = id;
            return j;
        }

        void erase(int& root, int i, int size = 1) {
            int *link = &root;
            while (*link > 0) {
                int v = *link;
                Node &a = nodes[v];
                int s = i >= a.cut;
                if constexpr (Rank) size = s ? size - a.left : a.left--;
                if (a.child[s] == ~i && size == 1) {
                    *link = a.child[s ^ 1];
                    a.cut = unused;
                    unused = v;
                    return;
                }
                link = &a.child[s];
            }
            assert(*link == ~i);
            if (size == 1) *link = 0;
        }

        int rank(int v, int size, int k) const {
            int count = 0;
            while (v > 0) {
                const Node &a = nodes[v];
                int s = k >= a.cut;
                if (s) count += a.left;
                size = s ? size - a.left : a.left;
                v = a.child[s];
            }
            return count + (~v < k ? size : 0);
        }
    };

    struct Histogram {
        int root = 0, last = -1, count = 0;
        Trie<true> tree;

        int collapse(int width) {
            int v = ~last;
            while (root) {
                Counted &a = tree.nodes[root];
                if ((a.cut & -a.cut) >= width) break;
                int parent = a.child[1];
                a.child[1] = v;
                count += a.left;
                v = root;
                root = parent;
            }
            return v;
        }

        void append(int k) {
            if (k != last && last >= 0) {
                int cut = split(k, last);
                int left = collapse(cut & -cut);
                int id = tree.nodes.size();
                tree.nodes.push_back({{cut, {left, root}}, count});
                root = id;
                count = 0;
            }
            last = k;
            ++count;
        }
    };

    static constexpr int block = 512;
    static constexpr int dense_limit = sizeof(Counted) / sizeof(int);
    vector<T> values;
    conditional_t<is_integral_v<T> && sizeof(T) <= 8, HashMap<T, int>, map<T, int>> positions;
    Trie<false> indices;
    vector<int> previous, successor;
    vector<Histogram> sparse;
    vector<BIT<int>> dense;

    static int below(const vector<int>& a, int l, int r, int x) {
        if (l == r) return 0;
        int result = 0;
#if defined(__GNUC__) && !defined(__clang__)
        int sums[8]{};
        for (; r - l >= 8; l += 8)
            for (int i = 0; i < 8; ++i) sums[i] += a[l + i] < x;
        for (int y : sums) result += y;
#endif
        for (; l < r; ++l) result += a[l] < x;
        return result;
    }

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
                int len = block * (j & -j);
                auto &h = sparse[j];
                h.tree.erase(h.root, bucket(old), len);
                h.tree.insert(h.root, bucket(p), len - 1);
            }
        }
    }

public:
    explicit PointSetRangeDistinct(const vector<T>& a)
        : values(a), previous(a.size(), -1), successor(a.size(), a.size()),
          sparse(a.size() / block + 1), dense(sparse.size()) {
        assert(a.size() <= size_t(numeric_limits<int>::max()));
        int n = a.size();
        indices.nodes.reserve(n);
        for (int i = 0; i < n; ++i) {
            previous[i] = indices.insert(positions[a[i]], i);
            if (previous[i] >= 0) successor[previous[i]] = i;
        }
        int blocks = n / block;
        for (int j = 1; j <= blocks; ++j) {
            auto end = previous.begin() + j * block;
            int len = block * (j & -j);
            if (j <= 1LL * dense_limit * len) {
                vector<int> freq(j + 1);
                for (auto it = end - len; it != end; ++it) ++freq[bucket(*it)];
                dense[j] = BIT<int>(freq);
            } else {
                sparse[j].tree.nodes.reserve(len);
                sparse[j].tree.nodes.emplace_back();
            }
        }
        if (blocks <= dense_limit * block) return;
        auto add = [&](int i, int key) {
            for (int j = i / block + 1; j <= blocks && !dense[j].size(); j += j & -j)
                sparse[j].append(key);
        };
        for (int i = 0; i < n; ++i) if (previous[i] < 0) add(i, 0);
        for (int i = 0; i < n; ++i) if (successor[i] < n) add(successor[i], bucket(i));
        for (int j = 1; j <= blocks; ++j)
            if (!dense[j].size()) sparse[j].root = sparse[j].collapse(numeric_limits<int>::max());
    }

    void set(int i, const T& x) {
        assert(0 <= i && i < (int)values.size());
        less<T> comp;
        if (!comp(values[i], x) && !comp(x, values[i])) return;
        int &root = positions[values[i]];
        indices.erase(root, i);
        if (!root) positions.erase(values[i]);
        int n = values.size();
        if (successor[i] < n) change(successor[i], previous[i]);
        int j = indices.insert(positions[x], i);
        int p = j, q = n;
        if (j > i) {
            p = previous[j];
            q = j;
        } else if (j >= 0) {
            q = successor[j];
        }
        change(i, p);
        if (q < n) change(q, i);
        values[i] = x;
    }

    int count(int l, int r) const {
        assert(0 <= l && l <= r && r <= (int)values.size());
        if (r - l <= block) return below(previous, l, r, l);
        int end = r - r % block;
        int result = below(previous, end, r, l) - l;
        result += below(successor, l - l % block, l, end);
        int k = l / block + 1;
        for (r /= block; r > 0; r -= r & -r) {
            if (r < k) {
                result += r * block;
                break;
            }
            if (dense[r].size()) result += dense[r].sum(k);
            else result += sparse[r].tree.rank(sparse[r].root, block * (r & -r), k);
        }
        return result;
    }
};

#endif

/**
 * @brief 配列の点更新・区間内の種類数
 */
