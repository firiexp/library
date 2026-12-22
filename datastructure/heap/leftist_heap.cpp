#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_HEAP_LEFTIST_HEAP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_HEAP_LEFTIST_HEAP_CPP

template<class T>
class LeftistHeap {
    static_assert(numeric_limits<int>::digits <= numeric_limits<unsigned char>::max());

    struct Node {
        T value, lazy;
        int id, left = -1, right = -1;
        unsigned char rank = 1, left_rank = 0;
    };

    struct Heap {
        int root = -1, count = 0;
    };

    vector<Node> nodes;
    vector<Heap> heaps;
    int free_head = -1;

    bool valid(int i) const { return 0 <= i && i < int(heaps.size()); }

    void apply(int v, const T &delta) {
        if (v == -1) return;
        auto &node = nodes[v];
        node.value += delta;
        node.lazy += delta;
    }

    void push_lazy(int v) {
        auto &node = nodes[v];
        if constexpr (is_arithmetic_v<T>) {
            if (node.lazy == T{}) return;
        }
        apply(node.left, node.lazy);
        apply(node.right, node.lazy);
        const T zero{};
        node.lazy = zero;
    }

    bool less(int a, int b) const {
        const auto &x = nodes[a], &y = nodes[b];
        bool smaller = x.value < y.value, larger = y.value < x.value;
        return smaller || (!larger && x.id < y.id);
    }

    int merge(int a, int b) {
        if (a == -1) return b;
        if (b == -1) return a;
        return merge_nonempty(a, b);
    }

    int merge_nonempty(int a, int b) {
        int path[2 * numeric_limits<int>::digits], len = 0;
        do {
            if (!less(a, b)) swap(a, b);
            push_lazy(a);
            path[len++] = a;
            a = nodes[a].right;
        } while (a != -1);
        auto rank = nodes[b].rank;
        while (len) {
            a = path[--len];
            auto &node = nodes[a];
            node.right = b;
            if (node.left_rank < rank) {
                swap(node.left, node.right);
                swap(node.left_rank, rank);
            }
            node.rank = ++rank;
            b = a;
        }
        return b;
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
        return nodes[heaps[i].root].value;
    }

    pair<T, int> top_with_id(int i) const {
        assert(!empty(i));
        const auto &node = nodes[heaps[i].root];
        return {node.value, node.id};
    }

    void push(int i, const T &value, int id = -1) {
        assert(valid(i));
        int v = free_head;
        if (v == -1) {
            assert(nodes.size() < size_t(numeric_limits<int>::max()));
            v = int(nodes.size());
            nodes.push_back({value, T{}, id});
        } else {
            free_head = nodes[v].left;
            nodes[v] = {value, T{}, id};
        }
        heaps[i].root = merge(heaps[i].root, v);
        ++heaps[i].count;
    }

    void pop(int i) {
        assert(!empty(i));
        int v = heaps[i].root;
        push_lazy(v);
        heaps[i].root = merge(nodes[v].left, nodes[v].right);
        nodes[v].left = free_head;
        free_head = v;
        --heaps[i].count;
    }

    void meld(int i, int j) {
        assert(valid(i) && valid(j));
        if (i == j) return;
        heaps[i].root = merge(heaps[i].root, heaps[j].root);
        heaps[i].count += heaps[j].count;
        heaps[j] = {};
    }

    void add_all(int i, const T &delta) {
        assert(valid(i));
        apply(heaps[i].root, delta);
    }
};

#endif

/**
 * @brief 併合・一括加算付きヒープ(Leftist Heap)
 */
