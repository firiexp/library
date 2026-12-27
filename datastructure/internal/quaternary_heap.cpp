#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_INTERNAL_QUATERNARY_HEAP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_INTERNAL_QUATERNARY_HEAP_CPP

namespace heap_detail {
template<class T, class Compare>
class QuaternaryHeap {
    using Size = std::size_t;
    static constexpr bool scalar = std::is_arithmetic_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8;
    std::vector<T> heap;
    Compare comp;

    void up(Size root, Size i, T value) {
        while (i > root) {
            Size p = (i - 1) / 4;
            if (!comp(heap[p], value)) break;
            heap[i] = std::move(heap[p]);
            i = p;
        }
        heap[i] = std::move(value);
    }

    template<bool bottom_up>
    void down(Size root, Size n, T value) {
        Size full = (n - 1) / 4, i = root;
        while (i < full) {
            Size c = i * 4 + 1;
            if constexpr (bottom_up) {
                T a = heap[c], b = heap[c + 1], d = heap[c + 2], e = heap[c + 3];
                bool x = comp(a, b), y = comp(d, e);
                T l = x ? b : a, r = y ? e : d;
                bool right = comp(l, r);
                heap[i] = right ? r : l;
                i = c + (right ? 2 + y : int(x));
            } else {
                Size j = c;
                if (comp(heap[j], heap[c + 1])) j = c + 1;
                if (comp(heap[j], heap[c + 2])) j = c + 2;
                if (comp(heap[j], heap[c + 3])) j = c + 3;
                if (!comp(value, heap[j])) break;
                heap[i] = std::move(heap[j]);
                i = j;
            }
        }
        if (i == full && i * 4 + 1 < n) {
            Size c = i * 4 + 1, j = c;
            if (c + 1 < n && comp(heap[j], heap[c + 1])) j = c + 1;
            if (c + 2 < n && comp(heap[j], heap[c + 2])) j = c + 2;
            if (!bottom_up && !comp(value, heap[j])) {
                heap[i] = std::move(value);
                return;
            }
            heap[i] = std::move(heap[j]);
            i = j;
        }
        if constexpr (bottom_up) up(root, i, std::move(value));
        else heap[i] = std::move(value);
    }

    void replace(Size n, T value) {
        if (n == 1 || !comp(value, heap[0])) heap[0] = std::move(value);
        else if (n < 1024) down<false>(0, n, std::move(value));
        else down<scalar>(0, n, std::move(value));
    }

public:
    explicit QuaternaryHeap(std::vector<T> values = {}, Compare compare = Compare{})
        : heap(std::move(values)), comp(std::move(compare)) {
        Size n = heap.size();
        for (Size i = (n + 2) / 4; i; --i) down<scalar>(i - 1, n, std::move(heap[i - 1]));
    }

    bool empty() const { return heap.empty(); }
    Size size() const { return heap.size(); }
    const std::vector<T> &values() const { return heap; }

    typename std::vector<T>::const_reference top() const {
        assert(!empty());
        return heap.front();
    }

    void push(T value) {
        Size i = heap.size();
        heap.push_back(std::move(value));
        if (i && comp(heap[(i - 1) / 4], heap[i])) {
            T x = std::move(heap[i]);
            Size p = (i - 1) / 4;
            heap[i] = std::move(heap[p]);
            up(0, p, std::move(x));
        }
    }

    void pop() {
        assert(!empty());
        if (heap.size() > 1) replace(heap.size() - 1, std::move(heap.back()));
        heap.pop_back();
    }

    void replace_top(T value) {
        assert(!empty());
        if (heap.size() >= 5 && !comp(value, heap[1]) && !comp(value, heap[2])
            && !comp(value, heap[3]) && !comp(value, heap[4])) heap[0] = std::move(value);
        else replace(heap.size(), std::move(value));
    }

    void clear() { heap.clear(); }
};
}

#endif

/**
 * @brief 4 分ヒープ
 */
