#ifndef FIRIEXP_LIBRARY_GRAPH_INTERNAL_BLOCK_LIST_CPP
#define FIRIEXP_LIBRARY_GRAPH_INTERNAL_BLOCK_LIST_CPP

namespace graph_detail {
template<class T>
struct BlockList {
    struct Row {
        typename std::vector<T>::const_iterator first, last;

        auto begin() const { return first; }
        auto end() const { return last; }
        std::size_t size() const { return last - first; }
        bool empty() const { return first == last; }
        typename std::vector<T>::const_reference operator[](std::size_t i) const {
            assert(i < size());
            return first[i];
        }
    };

    struct Iterator {
        const BlockList* rows;
        std::size_t index;

        Row operator*() const { return (*rows)[index]; }
        Iterator& operator++() {
            ++index;
            return *this;
        }
        bool operator!=(const Iterator& rhs) const { return rows != rhs.rows || index != rhs.index; }
    };

    std::vector<T> data;
    std::vector<std::size_t> ends;

    void reset(int n, std::size_t capacity) {
        assert(n >= 0);
        data.clear();
        ends.clear();
        data.reserve(capacity);
        ends.reserve(n);
    }

    std::size_t size() const { return ends.size(); }
    bool empty() const { return ends.empty(); }
    Iterator begin() const { return {this, 0}; }
    Iterator end() const { return {this, size()}; }

    Row operator[](std::size_t i) const {
        assert(i < size());
        return {data.begin() + (i ? ends[i - 1] : 0), data.begin() + ends[i]};
    }

    void allocate() {
        std::size_t total = 0;
        for (auto &end : ends) {
            std::size_t count = end;
            assert(count <= data.max_size() - total);
            end = total;
            total += count;
        }
        data.resize(total);
    }

    void finish() { ends.push_back(data.size()); }
};
}

#endif

/**
 * @brief グラフの頂点列と辺列の一括格納
 */
