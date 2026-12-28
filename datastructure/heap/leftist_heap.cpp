#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_HEAP_LEFTIST_HEAP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_HEAP_LEFTIST_HEAP_CPP

template<class T>
class LeftistHeap {
    static void add(T &x, const T &y) {
#if defined(__SIZEOF_INT128__)
        if constexpr (is_same_v<T, __int128_t>) x = T(__uint128_t(x) + __uint128_t(y));
        else
#endif
        if constexpr (is_integral_v<T> && is_signed_v<T>) {
            using U = make_unsigned_t<T>;
            x = T(U(x) + U(y));
        } else x += y;
    }

    static bool before(const T &a, int i, const T &b, int j) {
        return a < b || (!(b < a) && i < j);
    }

    struct Item {
        T value;
        int id;
        bool operator<(const Item &b) const {
            return before(value, id, b.value, b.id);
        }
    };

    static constexpr int capacity = 256;

    struct Node {
        T value{}, lazy{};
        int id, left = -1, right = -1;
        unsigned weight : numeric_limits<int>::digits;
        unsigned dirty : 1;
        Node() : weight(1), dirty(0) {}

        Item item() const { return {value, id}; }

        void set(const Item &key) {
            value = key.value;
            id = key.id;
        }

        void insert(vector<Item> &rest, Item key) {
            if (before(key.value, key.id, value, id)) {
                Item old = item();
                set(key);
                key = old;
            }
            int p = int(rest.size());
            rest.push_back(key);
            while (p && key < rest[(p - 1) / 2]) {
                rest[p] = rest[(p - 1) / 2];
                p = (p - 1) / 2;
            }
            rest[p] = key;
        }

        void advance(vector<Item> &rest) {
            set(rest[0]);
            auto key = rest.back();
            rest.pop_back();
            int p = 0, n = int(rest.size());
            if (n == 16 && rest.capacity() >= 64) vector<Item>(rest).swap(rest);
            if (!n) return;
            while (2 * p + 1 < n) {
                int i = 2 * p + 1;
                if (i + 1 < n && rest[i + 1] < rest[i]) ++i;
                if (!(rest[i] < key)) break;
                rest[p] = rest[i];
                p = i;
            }
            rest[p] = key;
        }
    };

    struct Heap { int root = -1, batch = -1, count = 0; };
    vector<Node> nodes;
    vector<vector<Item>> blocks;
    vector<Heap> heaps;
    int free_head = -1;

    bool valid(int i) const { return 0 <= i && i < int(heaps.size()); }

    bool multi(int v) const { return v < int(blocks.size()) && !blocks[v].empty(); }

    void apply(int v, const T &delta) {
        if (v < 0) return;
        auto &node = nodes[v];
        add(node.value, delta);
        if (node.left < 0 && !multi(v)) return;
        if (node.dirty) add(node.lazy, delta);
        else node.lazy = delta;
        node.dirty = true;
    }

    void push_lazy(int v) {
        auto &node = nodes[v];
        if (!node.dirty) return;
        apply(node.left, node.lazy);
        apply(node.right, node.lazy);
        if (multi(v)) {
            for (auto &key : blocks[v]) add(key.value, node.lazy);
        }
        node.dirty = false;
    }

    int weight(int v) const { return v < 0 ? 0 : int(nodes[v].weight); }

    bool less(int a, int b) const {
        const auto &x = nodes[a], &y = nodes[b];
        return before(x.value, x.id, y.value, y.id);
    }

    int merge(int a, int b) {
        if (b < 0) return a;
        int root, *out = &root;
        while (a >= 0) {
            if (!less(a, b)) swap(a, b);
            push_lazy(a);
            *out = a;
            auto &x = nodes[a];
            a = x.right;
            int right = weight(a);
            int left = x.weight - 1 - right;
            int extra = weight(b);
            x.weight += extra;
            if (left < right + extra) {
                x.right = x.left;
                out = &x.left;
            } else out = &x.right;
        }
        *out = b;
        return root;
    }

    void release(int v) {
        assert(!multi(v) && nodes[v].weight == 1 && !nodes[v].dirty);
        nodes[v].left = free_head;
        free_head = v;
    }

    int batch_size(int v) const {
        return multi(v) ? int(blocks[v].size()) + 1 : 1;
    }

    void combine(Heap &h, int v) {
        if (h.batch < 0) {
            h.batch = v;
            return;
        }
        if (batch_size(h.batch) < batch_size(v)) swap(h.batch, v);
        int u = h.batch;
        if (!multi(u)) {
            h.root = merge(h.root, merge(u, v));
            h.batch = -1;
        } else if (batch_size(u) + batch_size(v) >= capacity) {
            h.root = merge(h.root, u);
            h.batch = v;
        } else {
            push_lazy(u);
            push_lazy(v);
            nodes[u].insert(blocks[u], nodes[v].item());
            if (multi(v)) {
                for (const auto &z : blocks[v]) nodes[u].insert(blocks[u], z);
                if (blocks[v].capacity() > 16) vector<Item>().swap(blocks[v]);
                else blocks[v].clear();
            }
            release(v);
        }
    }

    int first(const Heap &h) const {
        if (h.batch < 0) return h.root;
        if (h.root < 0) return h.batch;
        return less(h.root, h.batch) ? h.root : h.batch;
    }

public:
    explicit LeftistHeap(int m) {
        assert(m >= 0);
        heaps.resize(m);
    }

    bool empty(int i) const { return size(i) == 0; }

    int size(int i) const {
        assert(valid(i));
        return heaps[i].count;
    }

    T top(int i) const {
        assert(!empty(i));
        return nodes[first(heaps[i])].value;
    }

    pair<T, int> top_with_id(int i) const {
        assert(!empty(i));
        const auto &node = nodes[first(heaps[i])];
        return {node.value, node.id};
    }

    void push(int i, const T &value, int id = -1) {
        assert(valid(i));
        auto &h = heaps[i];
        assert(h.count < numeric_limits<int>::max());
        ++h.count;
        if (h.batch >= 0) {
            push_lazy(h.batch);
            if (int(blocks.size()) <= h.batch) blocks.resize(h.batch + 1);
            nodes[h.batch].insert(blocks[h.batch], {value, id});
            if (blocks[h.batch].size() + 1 == capacity) {
                h.root = merge(h.root, h.batch);
                h.batch = -1;
            }
            return;
        }
        int v = free_head;
        if (v < 0) {
            assert(nodes.size() < size_t(numeric_limits<int>::max()));
            v = int(nodes.size());
            nodes.emplace_back();
        } else free_head = nodes[v].left;
        nodes[v].left = -1;
        nodes[v].set({value, id});
        h.batch = v;
    }

    void pop(int i) {
        assert(!empty(i));
        auto &h = heaps[i];
        --h.count;
        int v = first(h);
        auto &x = nodes[v];
        push_lazy(v);
        if (multi(v)) {
            x.advance(blocks[v]);
            if ((x.left < 0 || !less(x.left, v)) && (x.right < 0 || !less(x.right, v))) return;
            h.root = merge(x.left, x.right);
            x.left = x.right = -1;
            x.weight = 1;
            h.root = merge(h.root, v);
            return;
        }
        if (v == h.batch) h.batch = -1;
        else {
            h.root = merge(x.left, x.right);
            x.weight = 1;
            x.right = -1;
        }
        release(v);
    }

    void meld(int i, int j) {
        assert(valid(i) && valid(j));
        if (i == j) return;
        auto &a = heaps[i], &b = heaps[j];
        assert(a.count <= numeric_limits<int>::max() - b.count);
        a.root = merge(a.root, b.root);
        if (b.batch >= 0) combine(a, b.batch);
        a.count += b.count;
        b = {};
    }

    void add_all(int i, const T &delta) {
        assert(valid(i));
        apply(heaps[i].root, delta);
        apply(heaps[i].batch, delta);
    }
};

#endif

/**
 * @brief 併合・一括加算付きヒープ(Leftist Heap)
 */
