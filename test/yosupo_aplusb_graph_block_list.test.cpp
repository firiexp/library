#define STANDALONE

#include <cassert>
#include <cstddef>
#include <limits>
#include <vector>

#include "../graph/internal/block_list.cpp"

struct Item {
    int value;
    explicit Item(int value) : value(value) {}
    Item(Item &&) = default;
};

template<class T>
void check(T lo, T hi) {
    graph_detail::BlockList<T> rows;
    assert(rows.empty());
    rows.ends = {0, 2, 0, 1, 0};
    rows.allocate();
    rows.data[rows.ends[1]++] = lo;
    rows.data[rows.ends[3]++] = hi;
    rows.data[rows.ends[1]++] = hi;
    const auto copy = rows;
    rows.reset(1, 1);
    rows.finish();
    assert(rows.size() == 1 && rows[0].empty());
    assert(copy.size() == 5 && copy[0].empty() && copy[2].empty() && copy[4].empty());
    assert(copy[1].size() == 2 && copy[1][0] == lo && copy[1][1] == hi);
    assert(copy[3].size() == 1 && *copy[3].begin() == hi);
    std::size_t index = 0;
    for (auto row : copy) {
        assert(row.begin() == copy[index].begin() && row.end() == copy[index].end());
        ++index;
    }
    assert(index == copy.size());
}

int main() {
    check(false, true);
    check(std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
    check(0u, std::numeric_limits<unsigned>::max());
    check(std::numeric_limits<long long>::min(), std::numeric_limits<long long>::max());
    check(0ULL, std::numeric_limits<unsigned long long>::max());
    graph_detail::BlockList<Item> items;
    items.reset(2, 1);
    items.finish();
    items.data.emplace_back(42);
    items.finish();
    assert(items[0].empty() && items[1][0].value == 42);
    int sum = 0;
    for (auto row : items) {
        for (const auto& x : row) sum += x.value;
    }
    assert(sum == 42);
}
