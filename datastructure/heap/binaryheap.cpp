#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_HEAP_BINARYHEAP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_HEAP_BINARYHEAP_CPP

#include "../internal/quaternary_heap.cpp"

template<class T, class Compare = std::less<T>, class SumT = std::common_type_t<T, long long>>
class BinaryHeap {
    SumT total{};
    heap_detail::QuaternaryHeap<T, Compare> heap;

    static SumT sum_of(const std::vector<T> &values) {
        SumT s{};
        for (const auto &x : values) s += static_cast<SumT>(x);
        return s;
    }

public:
    explicit BinaryHeap(std::vector<T> values = {}, Compare compare = Compare{})
        : total(sum_of(values)), heap(std::move(values), std::move(compare)) {}

    bool empty() const { return heap.empty(); }
    std::size_t size() const { return heap.size(); }
    SumT sum() const { return empty() ? SumT{} : total; }

    T top() const { return heap.top(); }

    void push(T value) {
        SumT next = sum();
        next += static_cast<SumT>(value);
        heap.push(std::move(value));
        total = std::move(next);
    }

    void pop() {
        assert(!empty());
        if (size() == 1) return clear();
        total -= static_cast<SumT>(heap.top());
        heap.pop();
    }

    void clear() {
        heap.clear();
        total = SumT{};
    }
};

#endif

/**
 * @brief 総和付きヒープ
 */
