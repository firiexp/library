#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_HEAP_DOUBLE_ENDED_PRIORITY_QUEUE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_HEAP_DOUBLE_ENDED_PRIORITY_QUEUE_CPP

template<class T>
class DoubleEndedPriorityQueue {
    std::vector<T> heap;

    std::size_t endpoint(std::size_t node, bool upper) const {
        std::size_t low = 2 * node;
        return low + (upper && low + 1 < size());
    }

    bool order_pair(std::size_t node) {
        std::size_t low = 2 * node;
        if (low + 1 == size() || !(heap[low + 1] < heap[low])) return false;
        std::iter_swap(heap.begin() + low, heap.begin() + low + 1);
        return true;
    }

    template<bool Upper>
    static bool precedes(const T &a, const T &b) {
        return Upper ? b < a : a < b;
    }

    template<bool Upper, bool Large = false>
    void sift_down(std::size_t i, T value) {
        const std::size_t n = size();
        const std::size_t nodes = (n + 1) / 2;
        while (i / 2 < nodes / 2) {
            std::size_t child = 2 * (i / 2) + 1;
            std::size_t j = 2 * child + Upper;
            if (Large && j + 2 < n) {
                j += 2 * precedes<Upper>(heap[j + 2], heap[j]);
            } else {
                j = endpoint(child, Upper);
                if (child + 1 < nodes) {
                    std::size_t k = endpoint(child + 1, Upper);
                    if (precedes<Upper>(heap[k], heap[j])) j = k;
                }
            }
            if (!precedes<Upper>(heap[j], value)) break;
            heap[i] = std::move(heap[j]);
            i = j;
        }
        if ((i ^ 1) < n) {
            if (!precedes<Upper>(heap[i ^ 1], value)) {
                heap[i] = std::move(value);
                return;
            }
            heap[i] = std::move(heap[i ^ 1]);
            i ^= 1;
        }
        while (i >= 2) {
            std::size_t parent = 2 * ((i - 2) / 4) + !Upper;
            if (!precedes<Upper>(heap[parent], value)) break;
            heap[i] = std::move(heap[parent]);
            i = parent;
        }
        heap[i] = std::move(value);
    }

    template<bool Upper>
    T pop_end() {
        assert(!empty());
        std::size_t i = Upper && size() > 1;
        T result = std::move(heap[i]);
        if (i + 1 == size()) {
            heap.pop_back();
        } else {
            T last = std::move(heap.back());
            heap.pop_back();
            if (size() >= 2048) sift_down<Upper, true>(i, std::move(last));
            else sift_down<Upper>(i, std::move(last));
        }
        return result;
    }

public:
    using const_reference = typename std::vector<T>::const_reference;

    DoubleEndedPriorityQueue() = default;

    explicit DoubleEndedPriorityQueue(std::vector<T> values) : heap(std::move(values)) {
        for (std::size_t node = (size() + 1) / 2; node > 0; ) {
            --node;
            order_pair(node);
            if (node < (size() + 1) / 4) {
                sift_down<false>(2 * node, std::move(heap[2 * node]));
                sift_down<true>(2 * node + 1, std::move(heap[2 * node + 1]));
            }
        }
    }

    bool empty() const { return heap.empty(); }
    std::size_t size() const { return heap.size(); }
    void reserve(std::size_t capacity) { heap.reserve(capacity); }

    const_reference min() const {
        assert(!empty());
        return heap.front();
    }

    const_reference max() const {
        assert(!empty());
        return heap[endpoint(0, true)];
    }

    void push(T value) {
        heap.push_back(std::move(value));
        std::size_t i = size() - 1;
        if (order_pair(i / 2)) --i;
        while (i >= 2) {
            std::size_t parent = 2 * ((i / 2 - 1) / 2);
            if (heap[parent + 1] < heap[i]) ++parent;
            else if (!(heap[i] < heap[parent])) break;
            std::iter_swap(heap.begin() + i, heap.begin() + parent);
            i = parent;
        }
    }

    T pop_min() { return pop_end<false>(); }
    T pop_max() { return pop_end<true>(); }
};

#endif

/**
 * @brief 両端優先度付きキュー
 */
