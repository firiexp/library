#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_BINARYTRIE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_BINARYTRIE_CPP

template<class T, size_t X>
struct Binarytrie {
    struct Node {
        int cnt;
        int nxt[4];
        Node() : cnt(0), nxt{-1, -1, -1, -1} {}
    };

    vector<Node> nodes;

    Binarytrie() : nodes(1) {}

    explicit Binarytrie(const vector<T> &v) : Binarytrie() {
        reserve((int)v.size());
        for (const T &x : v) add(x);
    }

    static Binarytrie from_sorted(const vector<T> &v) {
        Binarytrie trie;
        int distinct = !v.empty();
        for (size_t i = 1; i < v.size(); ++i) distinct += v[i] != v[i - 1];
        trie.reserve(distinct);
        for (size_t i = 0; i < v.size();) {
            size_t j = i + 1;
            while (j < v.size() && v[j] == v[i]) ++j;
            trie.add(v[i], int(j - i));
            i = j;
        }
        return trie;
    }

    void reserve(int n) {
        if (n <= 0) return;
        size_t limit = n;
        size_t width = 1, extra = 0;
        for (size_t depth = 0; depth < X; ++depth) {
            width += min(width, limit - width);
            if ((X - depth) % 2 == 1) extra += width;
        }
        nodes.reserve(nodes.size() + extra);
    }

    int size() const {
        return nodes[0].cnt;
    }

    bool empty() const {
        return nodes[0].cnt == 0;
    }

    void xor_all(T mask) {
        lazy_xor ^= mask;
    }

    int count(const T &x) const {
        T key = x ^ lazy_xor;
        int p = 0;
        for (int i = 2 * (levels - 1); i >= 0; i -= 2) {
            int f = (key >> i) & 3;
            p = nodes[p].nxt[f];
            if (p == -1) return 0;
        }
        return nodes[p].cnt;
    }

    bool contains(const T &x) const {
        return count(x) > 0;
    }

    void add(const T &x, int k = 1) {
        assert(k >= 0);
        if (k == 0) return;
        T key = x ^ lazy_xor;
        int p = 0;
        nodes[p].cnt += k;
        for (int i = 2 * (levels - 1); i >= 0; i -= 2) {
            int f = (key >> i) & 3;
            int to = nodes[p].nxt[f];
            if (to == -1) {
                to = make_node();
                nodes[p].nxt[f] = to;
            }
            p = to;
            nodes[p].cnt += k;
        }
    }

    bool erase(const T &x, int k = 1) {
        assert(k >= 0);
        if (k == 0) return true;
        T key = x ^ lazy_xor;
        array<int, levels + 1> path;
        int p = 0;
        path[0] = p;
        for (int i = 2 * (levels - 1), d = 1; i >= 0; i -= 2, ++d) {
            int f = (key >> i) & 3;
            p = nodes[p].nxt[f];
            if (p == -1) return false;
            path[d] = p;
        }
        if (nodes[p].cnt < k) return false;
        for (int v : path) nodes[v].cnt -= k;
        for (int d = levels; d > 0; --d) {
            int v = path[d];
            if (nodes[v].cnt != 0) break;
            int f = (key >> (2 * (levels - d))) & 3;
            nodes[path[d - 1]].nxt[f] = -1;
            nodes[v].nxt[0] = free_head;
            free_head = v;
        }
        return true;
    }

    T xor_min(const T &x) const {
        assert(!empty());
        T key = x ^ lazy_xor;
        int p = 0;
        T ret = 0;
        for (int i = 2 * (levels - 1); i >= 0; i -= 2) {
            int f = (key >> i) & 3;
            int d = 0;
            while (nodes[p].nxt[f ^ d] < 0) ++d;
            ret |= T(d) << i;
            p = nodes[p].nxt[f ^ d];
        }
        return ret;
    }

    T min_element(T x = 0) const {
        return xor_min(x) ^ x;
    }

    T max_element(T x = 0) const {
        T y = x ^ bit_mask();
        return xor_min(y) ^ y;
    }

    T kth_element(int k, T xor_mask = 0) const {
        assert(0 <= k && k < size());
        xor_mask ^= lazy_xor;
        int p = 0;
        T value = 0;
        for (int i = 2 * (levels - 1); i >= 0; i -= 2) {
            int f = (xor_mask >> i) & 3;
            for (int d = 0; d < 4; ++d) {
                int to = nodes[p].nxt[f ^ d];
                if (to < 0) continue;
                if (k < nodes[to].cnt) {
                    value |= T(f ^ d) << i;
                    p = to;
                    break;
                }
                k -= nodes[to].cnt;
            }
        }
        return value ^ lazy_xor;
    }

    int count_less(T bound, T xor_mask = 0) const {
        xor_mask ^= lazy_xor;
        int p = 0, result = 0;
        for (int i = 2 * (levels - 1); i >= 0 && p >= 0; i -= 2) {
            int f = (xor_mask >> i) & 3;
            int b = (bound >> i) & 3;
            for (int d = 0; d < b; ++d) {
                int to = nodes[p].nxt[f ^ d];
                if (to >= 0) result += nodes[to].cnt;
            }
            p = nodes[p].nxt[f ^ b];
        }
        return result;
    }

private:
    static constexpr int levels = (X + 1) / 2;
    int free_head = -1;
    T lazy_xor = 0;

    int make_node() {
        if (free_head == -1) {
            nodes.emplace_back();
            return (int)nodes.size() - 1;
        }
        int v = free_head;
        free_head = nodes[v].nxt[0];
        nodes[v] = Node();
        return v;
    }

    static constexpr T bit_mask() {
        if constexpr (X == sizeof(T) * 8) return T(-1);
        else return T((make_unsigned_t<T>(1) << X) - 1);
    }
};

#endif

/**
 * @brief Binary Trie
 */
