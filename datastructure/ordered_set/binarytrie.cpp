#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_BINARYTRIE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_BINARYTRIE_CPP

template<class T, size_t X>
struct Binarytrie {
    static_assert(numeric_limits<T>::is_bounded && numeric_limits<T>::is_integer
                  && X <= numeric_limits<T>::digits);
    using U = make_unsigned_t<T>;
    static constexpr bool inline_key = X <= numeric_limits<int>::digits;
    static constexpr int bits = 4;
    static constexpr int width = 1 << bits;
    static constexpr int levels = (X + bits - 1) / bits;

    struct Link {
        static constexpr unsigned fork_flag = unsigned(numeric_limits<int>::max()) + 1;
        int to = 0;
        unsigned count = 0;

        int leaf_index() const { return -1 - to; }
        bool is_fork() const { return count >= fork_flag; }
        int size() const { return count & (fork_flag - 1); }
    };

    struct Node {
        T key;
        unsigned char shift;
        unsigned short used = 0;
        Link child[width]{};

        int near(int d) const {
            static constexpr auto table = []() {
                array<array<unsigned char, 8>, 1 << 8> a{};
                for (int i = 1; i < (1 << 8); ++i) {
                    for (int j = 0; j < 8; ++j) {
                        int k = 0;
                        while (!(i >> (j ^ k) & 1)) ++k;
                        a[i][j] = j ^ k;
                    }
                }
                return a;
            }();
            if (child[d].to) return d;
            int j = d & 8;
            if (!(used & (255 << j))) j ^= 8;
            return j + table[used >> j & 255][d & 7];
        }
    };

    struct Fork {
        T key;
        unsigned char shift, a, b;
        Link child[2];

        int near(int d) const {
            return (a ^ d) > (b ^ d);
        }
    };

    vector<Fork> forks;
    vector<Node> nodes;
    vector<T> keys;
    vector<int> unused;
    Link root;

    Binarytrie() : forks(1), nodes(1) {}

    explicit Binarytrie(const vector<T> &v) : Binarytrie() {
        assert(v.size() <= size_t(numeric_limits<int>::max()));
        reserve(v.size());
        for (const T &x : v) add(x);
    }

    static Binarytrie from_sorted(const vector<T> &v) {
        assert(v.size() <= size_t(numeric_limits<int>::max()));
        assert(is_sorted(v.begin(), v.end()));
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
        size_t leaves = distinct + size_t(n), branches = leaves;
        if constexpr (X < numeric_limits<size_t>::digits) {
            constexpr size_t universe = size_t(1) << X;
            leaves = min(leaves, universe);
            branches = min(branches, 1 + (universe - 1 + width - 2) / (width - 1));
        }
        if constexpr (!inline_key) keys.reserve(leaves);
        forks.reserve(branches);
        nodes.reserve(min(branches, (leaves - 1) / 2 + 1));
    }

    int size() const { return root.size(); }
    bool empty() const { return !size(); }

    void xor_all(T mask) {
        assert(U(mask) <= U(bit_mask()));
        lazy_xor ^= mask;
    }

    int count(T x) const {
        T key = x ^ lazy_xor;
        Link p = start(key);
        while (p.to > 0) p = child(*this, p, key);
        return p.to && value(p) == key ? p.size() : 0;
    }

    bool contains(T x) const { return count(x) > 0; }

    void add(T x, int k = 1) {
        assert(0 <= k && k <= numeric_limits<int>::max() - size());
        assert(U(x) <= U(bit_mask()));
        if (!k) return;
        T key = x ^ lazy_xor;
        Link *p = &root;
        int shift = bits * (levels - 1);
        T prev = 0;
        while (p->to > 0) {
            if (p->is_fork()) {
                Fork &node = forks[p->to];
                prev = node.key;
                if (((U(prev) ^ U(key)) >> node.shift) >= width) break;
                int d = digit(key, node.shift);
                if (d != node.a && d != node.b) {
                    int v = free_node ? free_node : (int)nodes.size();
                    int id = p->to;
                    *p = {v, unsigned(p->size() + k)};
                    if (free_node) {
                        free_node = nodes[v].child[0].to;
                        nodes[v] = Node{prev, node.shift};
                    } else nodes.push_back(Node{prev, node.shift});
                    if (node.shift + bits == cut && nodes.size() >= 64) {
                        if (jump.empty()) jump.resize(1 << prefix);
                        jump[bucket(key)] = v;
                    }
                    nodes[v].used = (1u << node.a) | (1u << node.b) | (1u << d);
                    nodes[v].child[node.a] = node.child[0];
                    nodes[v].child[node.b] = node.child[1];
                    nodes[v].child[d] = {make_leaf(key), unsigned(k)};
                    node.child[0].count = free_fork;
                    free_fork = id;
                    return;
                }
                p->count += k;
                p = &node.child[d != node.a];
                shift = node.shift - bits;
            } else {
                Node &node = nodes[p->to];
                prev = node.key;
                if (((U(prev) ^ U(key)) >> node.shift) >= width) break;
                p->count += k;
                int d = digit(key, node.shift);
                p = &node.child[d];
                if (!p->to) {
                    node.used |= 1u << d;
                    *p = {make_leaf(key), unsigned(k)};
                    return;
                }
                shift = node.shift - bits;
            }
        }
        if (!p->to) {
            *p = {make_leaf(key), unsigned(k)};
            return;
        }
        if (p->to < 0) prev = value(*p);
        if (key == prev) {
            p->count += k;
            return;
        }
        U diff = U(key) ^ U(prev);
        while (!(diff >> shift)) shift -= bits;
        Link old = *p;
        make_fork(*p, key, shift, digit(prev, shift), digit(key, shift), old, {make_leaf(key), unsigned(k)});
    }

    bool erase(T x, int k = 1) {
        assert(k >= 0);
        if (!k) return true;
        T key = x ^ lazy_xor;
        array<Link*, levels> path;
        int depth = 0;
        Link *p = &root;
        while (p->to > 0) {
            assert(depth < levels);
            path[depth++] = p;
            p = &child(*this, *p, key);
        }
        if (p->size() < k || value(*p) != key) return false;
        for (int i = 0; i < depth; ++i) path[i]->count -= k;
        p->count -= k;
        if (p->count) return true;
        --distinct;
        if constexpr (!inline_key) unused.push_back(p->leaf_index());
        p->to = 0;
        if (!depth) return true;
        Link &parent = *path[depth - 1];
        if (parent.is_fork()) {
            Fork &node = forks[parent.to];
            int id = parent.to;
            parent = node.child[node.child[0].to == 0];
            node.child[0].count = free_fork;
            free_fork = id;
        } else {
            Node &node = nodes[parent.to];
            node.used ^= 1u << digit(key, node.shift);
            unsigned v = node.used & (node.used - 1);
            if (v & (v - 1)) return true;
            int a = node.near(0), b = node.near(width - 1);
            int id = parent.to;
            make_fork(parent, node.key, node.shift, a, b, node.child[a], node.child[b]);
            if (node.shift + bits == cut && !jump.empty()) jump[bucket(key)] = 0;
            node.child[0].to = free_node;
            free_node = id;
        }
        return true;
    }

    T xor_min(T x) const { return min_element(x) ^ x; }

    T min_element(T x = 0) const {
        assert(!empty() && U(x) <= U(bit_mask()));
        if (root.to < 0) return value(root) ^ lazy_xor;
        T key = x ^ lazy_xor;
        Link p = start(key);
        while (p.to > 0) {
            if (p.is_fork()) {
                const Fork &node = forks[p.to];
                p = node.child[node.near(digit(key, node.shift))];
            } else {
                const Node &node = nodes[p.to];
                p = node.child[node.near(digit(key, node.shift))];
            }
        }
        return value(p) ^ lazy_xor;
    }

    T max_element(T x = 0) const { return min_element(x ^ bit_mask()); }

    T kth_element(int k, T xor_mask = 0) const {
        assert(0 <= k && k < size() && U(xor_mask) <= U(bit_mask()));
        xor_mask ^= lazy_xor;
        Link p = root;
        while (p.to > 0) {
            if (p.is_fork()) {
                const Fork &node = forks[p.to];
                int d = node.near(digit(xor_mask, node.shift));
                int count = node.child[d].size();
                if (k >= count) {
                    k -= count;
                    d ^= 1;
                }
                p = node.child[d];
            } else {
                const Node &node = nodes[p.to];
                int f = digit(xor_mask, node.shift);
                int d = 0;
                while (k >= node.child[f ^ d].size()) k -= node.child[f ^ d++].size();
                p = node.child[f ^ d];
            }
        }
        return value(p) ^ lazy_xor;
    }

    int count_less(T bound, T xor_mask = 0) const {
        xor_mask ^= lazy_xor;
        Link p = root;
        int result = 0;
        while (p.to > 0) {
            if (p.is_fork()) {
                const Fork &node = forks[p.to];
                T value = node.key ^ xor_mask;
                if (((U(value) ^ U(bound)) >> node.shift) >= width)
                    return result + (value < bound ? p.size() : 0);
                int f = digit(xor_mask, node.shift);
                int b = digit(bound, node.shift);
                if ((node.a ^ f) < b) result += node.child[0].size();
                if ((node.b ^ f) < b) result += node.child[1].size();
                if ((node.a ^ f) != b && (node.b ^ f) != b) return result;
                p = node.child[(node.b ^ f) == b];
                continue;
            }
            const Node &node = nodes[p.to];
            T value = node.key ^ xor_mask;
            if (((U(value) ^ U(bound)) >> node.shift) >= width)
                return result + (value < bound ? p.size() : 0);
            int f = digit(xor_mask, node.shift);
            int b = digit(bound, node.shift);
            for (int d = 0; d < width; ++d) result += node.child[d].size() * int((f ^ d) < b);
            p = node.child[f ^ b];
        }
        if (p.to && (value(p) ^ xor_mask) < bound) result += p.size();
        return result;
    }

private:
    static constexpr int cut = levels > 3 ? bits * (levels - 3) : 0;
    static constexpr int prefix = cut ? X - cut : 0;
    vector<int> jump;

    static int bucket(T key) { return (U(key) >> cut) & ((1 << prefix) - 1); }

    Link start(T key) const {
        if (!jump.empty()) {
            int i = jump[bucket(key)];
            if (i) return {i, 0};
        }
        return root;
    }

    int distinct = 0, free_node = 0, free_fork = 0;
    T lazy_xor = 0;

    static unsigned char digit(T x, int shift) {
        return (U(x) >> shift) & (width - 1);
    }

    template<class Trie>
    static auto &child(Trie &trie, Link p, T key) {
        if (p.is_fork()) {
            auto &node = trie.forks[p.to];
            return node.child[digit(key, node.shift) != node.a];
        }
        auto &node = trie.nodes[p.to];
        return node.child[digit(key, node.shift)];
    }

    void make_fork(Link &p, T key, int shift, unsigned char a, unsigned char b, Link left, Link right) {
        int v = free_fork ? free_fork : (int)forks.size();
        p = {v, Link::fork_flag | unsigned(left.size() + right.size())};
        Fork node{key, (unsigned char)shift, a, b, {left, right}};
        if (free_fork) {
            free_fork = forks[v].child[0].count;
            forks[v] = node;
        } else {
            forks.push_back(node);
        }
    }

    T value(Link p) const {
        if constexpr (inline_key) return T(p.leaf_index());
        else return keys[p.leaf_index()];
    }

    int make_leaf(T key) {
        ++distinct;
        if constexpr (inline_key) return -1 - int(key);
        if (unused.empty()) {
            keys.push_back(key);
            return -int(keys.size());
        }
        int i = unused.back();
        unused.pop_back();
        keys[i] = key;
        return -1 - i;
    }

    static constexpr T bit_mask() {
        if constexpr (X >= numeric_limits<T>::digits) return numeric_limits<T>::max();
        else return T((make_unsigned_t<T>(1) << X) - 1);
    }
};

#endif

/**
 * @brief Binary Trie
 */
