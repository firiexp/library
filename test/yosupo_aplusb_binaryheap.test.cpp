#define STANDALONE

#include <bits/stdc++.h>

#include "../datastructure/heap/binaryheap.cpp"
#include "../datastructure/heap/binaryheap.cpp"

template<class Compare>
void check_order(Compare comp) {
    std::vector<int> values{4, -2, 0, 4, -2};
    BinaryHeap<int, Compare> heap(values, comp);
    std::multiset<int, Compare> expected(values.begin(), values.end(), comp);
    auto check = [&](const auto &q) {
        assert(q.size() == expected.size());
        assert(q.empty() == expected.empty());
        assert(q.sum() == std::accumulate(expected.begin(), expected.end(), 0LL));
        if (!q.empty()) assert(q.top() == *expected.rbegin());
    };

    std::mt19937 rng(667);
    check(heap);
    for (int i = 0; i < 5000; ++i) {
        if (i % 137 == 0) {
            auto copy = heap;
            check(copy);
            copy.clear();
            assert(copy.empty() && copy.sum() == 0);
            copy.push(17);
            assert(copy.top() == 17 && copy.sum() == 17);
            check(heap);
            heap.clear();
            expected.clear();
        } else if (expected.empty() || rng() % 2) {
            int value = int(rng() % 41) - 20;
            heap.push(value);
            expected.insert(value);
        } else {
            heap.pop();
            expected.erase(std::prev(expected.end()));
        }
        check(heap);
    }
    while (!expected.empty()) {
        heap.pop();
        expected.erase(std::prev(expected.end()));
        check(heap);
    }
}

int main() {
    check_order(std::less<int>{});
    check_order(std::greater<int>{});
    int pivot = 7;
    check_order([pivot](int a, int b) {
        return std::abs(a - pivot) < std::abs(b - pivot)
            || (std::abs(a - pivot) == std::abs(b - pivot) && a < b);
    });

    long long hi = std::numeric_limits<long long>::max();
    BinaryHeap<long long, std::less<long long>, __int128> wide({hi, hi});
    __int128 twice = static_cast<__int128>(hi) * 2;
    assert(wide.sum() == twice);
    wide.push(hi);
    assert(wide.sum() == twice + hi);
    wide.pop();
    assert(wide.sum() == twice);
    BinaryHeap<__int128> wider({twice});
    wider.push(1);
    assert(wider.top() == twice && wider.sum() == twice + 1);

    BinaryHeap<float, std::greater<float>, double> fractions({0.25f, 16777216.0f});
    assert(fractions.sum() == 16777216.25);
    fractions.push(-0.5f);
    assert(fractions.sum() == 16777215.75);
    decltype(fractions) assigned;
    assigned = fractions;
    fractions.pop();
    assert(fractions.sum() == 16777216.25);
    assert(assigned.top() == -0.5f && assigned.sum() == 16777215.75);
    fractions.clear();
    assert(fractions.sum() == 0);
    fractions.push(-0.75f);
    assert(fractions.sum() == -0.75);

    BinaryHeap<double, std::less<double>, long long> integers({-1.75, 3.25});
    assert(integers.sum() == 2);
    integers.push(-0.75);
    assert(integers.sum() == 2);
    integers.pop();
    assert(integers.sum() == -1);

    BinaryHeap<double> rounded({0.1, 0.2});
    rounded.pop();
    rounded.pop();
    assert(rounded.empty() && rounded.sum() == 0);
    rounded.push(0.125);
    assert(rounded.sum() == 0.125);
}
