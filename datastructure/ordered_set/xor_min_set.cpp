#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_XOR_MIN_SET_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_XOR_MIN_SET_CPP

class XorMinSet {
    struct Node {
        int key, shift;
        unsigned mask;
        int child[16];
    };
    vector<Node> tree;
    int spare = 0, count = 0;

    int allocate() {
        if (!spare) {
            tree.emplace_back();
            return int(tree.size()) - 1;
        }
        int v = spare;
        spare = tree[v].child[0];
        tree[v] = {};
        return v;
    }

    static int nearest(unsigned mask, int d) {
        if (!(mask & (255u << (d & 8)))) d ^= 8;
        if (!(mask & (15u << (d & 12)))) d ^= 4;
        if (!(mask & (3u << (d & 14)))) d ^= 2;
        if (!(mask & (1u << d))) d ^= 1;
        return d;
    }

public:
    XorMinSet() : tree(1) {}
    void reserve(int n) { tree.reserve(n + 1u); }
    int size() const { return count; }

    bool contains(int x) const {
        assert(x >= 0);
        int v = tree[0].child[0];
        while (v > 0) v = tree[v].child[(x >> tree[v].shift) & 15];
        return v == ~x;
    }

    bool insert(int x) {
        assert(x >= 0);
        int parent = 0, side = 0;
        int v = tree[0].child[0];
        while (v > 0) {
            auto& p = tree[v];
            if (((x ^ p.key) >> p.shift) >= 16) break;
            parent = v;
            side = (x >> p.shift) & 15;
            v = p.child[side];
        }
        if (v == ~x) return false;
        if (!v) {
            tree[parent].child[side] = ~x;
            tree[parent].mask |= 1u << side;
        } else {
            int y = v < 0 ? ~v : tree[v].key;
            int u = allocate();
            auto& p = tree[u];
            p.key = x;
            p.shift = (31 - __builtin_clz(x ^ y)) & ~3;
            int a = (x >> p.shift) & 15, b = (y >> p.shift) & 15;
            p.mask = (1u << a) | (1u << b);
            p.child[a] = ~x;
            p.child[b] = v;
            tree[parent].child[side] = u;
        }
        ++count;
        return true;
    }

    bool erase(int x) {
        assert(x >= 0);
        int* link = &tree[0].child[0];
        int* prev = nullptr;
        int side = 0;
        while (*link > 0) {
            auto& p = tree[*link];
            prev = link;
            side = (x >> p.shift) & 15;
            link = &p.child[side];
        }
        if (*link != ~x) return false;
        --count;
        *link = 0;
        if (prev) {
            int v = *prev;
            auto& p = tree[v];
            p.mask ^= 1u << side;
            if (!(p.mask & (p.mask - 1))) {
                *prev = p.child[__builtin_ctz(p.mask)];
                p.child[0] = spare;
                spare = v;
            }
        }
        return true;
    }

    int xor_min(int x) const {
        assert(x >= 0);
        int v = tree[0].child[0];
        if (!v) return -1;
        while (v > 0) {
            const auto& p = tree[v];
            int d = (x >> p.shift) & 15;
            v = p.child[d];
            if (!v) v = p.child[nearest(p.mask, d)];
        }
        return x ^ ~v;
    }
};

#endif

/**
 * @brief XOR 最小値を求める整数集合
 */
