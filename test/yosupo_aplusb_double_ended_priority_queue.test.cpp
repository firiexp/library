#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/heap/double_ended_priority_queue.cpp"

void check(const DoubleEndedPriorityQueue<int> &heap, const multiset<int> &expected) {
    assert(heap.size() == expected.size());
    assert(heap.empty() == expected.empty());
    if (!expected.empty()) {
        assert(heap.min() == *expected.begin());
        assert(heap.max() == *expected.rbegin());
    }
}

void pop(DoubleEndedPriorityQueue<int> &heap, multiset<int> &expected, bool upper) {
    auto it = upper ? prev(expected.end()) : expected.begin();
    int value = upper ? heap.pop_max() : heap.pop_min();
    assert(value == *it);
    expected.erase(it);
}

struct Key {
    int value;
    static inline int comparisons = 0;
    bool operator<(const Key &other) const {
        ++comparisons;
        return value < other.value;
    }
};

struct MoveOnly {
    unique_ptr<int> key;
    explicit MoveOnly(int x) : key(make_unique<int>(x)) {}
    bool operator<(const MoveOnly &other) const { return *key < *other.key; }
};

void check_move_only() {
    mt19937 rng(914);
    for (int n : {1, 2, 5, 6, 2047, 2048, 2049, 2050, 8193}) {
        vector<MoveOnly> values;
        multiset<int> expected;
        for (int i = 0; i < n; ++i) {
            int x = rng() % 1000;
            values.emplace_back(x);
            expected.insert(x);
        }
        DoubleEndedPriorityQueue<MoveOnly> heap(std::move(values));
        for (int i = 0; i < 3 * n; ++i) {
            if (i % 3 != 2) {
                int x = rng() % 1000;
                heap.push(MoveOnly(x));
                expected.insert(x);
            }
            assert(*heap.min().key == *expected.begin());
            assert(*heap.max().key == *expected.rbegin());
            bool upper = rng() & 1;
            auto it = upper ? prev(expected.end()) : expected.begin();
            MoveOnly x = upper ? heap.pop_max() : heap.pop_min();
            assert(*x.key == *it);
            expected.erase(it);
        }
        assert(heap.empty());
    }
}

int main() {
    check_move_only();
    mt19937 rng(563);
    for (int n = 0; n <= 130; ++n) {
        vector<int> values(n);
        for (int &v : values) v = int(rng() % 21) - 10;
        for (int mode = 0; mode < 3; ++mode) {
            DoubleEndedPriorityQueue<int> heap(values);
            multiset<int> expected(values.begin(), values.end());
            while (!expected.empty()) {
                check(heap, expected);
                pop(heap, expected, mode == 1 || (mode == 2 && expected.size() % 2));
            }
            check(heap, expected);
        }
    }

    DoubleEndedPriorityQueue<int> heap;
    heap.reserve(10000);
    multiset<int> expected;
    for (int i = 0; i < 100000; ++i) {
        if (expected.empty() || rng() % 2) {
            int value = int(rng() % 101) - 50;
            heap.push(value);
            expected.insert(value);
        } else {
            pop(heap, expected, rng() % 2);
        }
        check(heap, expected);
    }

    vector<Key> values(16384);
    for (int i = 0; i < (int)values.size(); ++i) values[i].value = i;
    DoubleEndedPriorityQueue<Key> ordered(std::move(values));
    assert(Key::comparisons < 6 * (int)ordered.size());
    assert(ordered.min().value == 0 && ordered.max().value == 16383);
}
