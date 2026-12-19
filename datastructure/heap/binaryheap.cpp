#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_HEAP_BINARYHEAP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_HEAP_BINARYHEAP_CPP

template<class T, class Compare = std::less<T>, class SumT = std::common_type_t<T, long long>>
class BinaryHeap {
    std::vector<T> heap;
    Compare comp;
    SumT total{};

public:
    explicit BinaryHeap(std::vector<T> values = {}, Compare compare = Compare{})
        : heap(std::move(values)), comp(std::move(compare)) {
        for (const auto &value : heap) total += static_cast<SumT>(value);
        std::make_heap(heap.begin(), heap.end(), comp);
    }

    bool empty() const { return heap.empty(); }
    std::size_t size() const { return heap.size(); }
    SumT sum() const { return empty() ? SumT{} : total; }

    T top() const {
        assert(!empty());
        return heap.front();
    }

    void push(T value) {
        SumT next = sum();
        next += static_cast<SumT>(value);
        heap.push_back(std::move(value));
        std::push_heap(heap.begin(), heap.end(), comp);
        total = std::move(next);
    }

    void pop() {
        assert(!empty());
        std::pop_heap(heap.begin(), heap.end(), comp);
        total -= static_cast<SumT>(heap.back());
        heap.pop_back();
    }

    void clear() { heap.clear(); }
};

#endif

/**
 * @brief 総和付き二分ヒープ
 */
