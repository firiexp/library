#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../datastructure/heap/leftist_heap.cpp"

void self_check() {
    mt19937 rng(133);
    LeftistHeap<long long> heap(32);
    vector<multiset<long long>> expected(32);
    for (int step = 0; step < 50000; ++step) {
        int i = rng() % 32, j = rng() % 32, type = rng() % 6;
        long long x = int(rng() % 2001) - 1000;
        if (type < 2) {
            heap.push(i, x);
            expected[i].insert(x);
        } else if (type == 2 && !expected[i].empty()) {
            heap.pop(i);
            expected[i].erase(expected[i].begin());
        } else if (type == 3) {
            heap.meld(i, j);
            if (i != j) expected[i].merge(expected[j]);
        } else if (type == 4) {
            heap.add_all(i, x);
            multiset<long long> next;
            for (long long value : expected[i]) next.insert(value + x);
            expected[i].swap(next);
        } else {
            heap.meld(i, i);
        }
        for (int k = 0; k < 32; ++k) {
            assert(heap.size(k) == (int)expected[k].size());
            assert(heap.empty(k) == expected[k].empty());
            if (!heap.empty(k)) assert(heap.top(k) == *expected[k].begin());
        }
    }
    auto copy = heap;
    for (int i = 0; i < 32; ++i) {
        for (long long x : expected[i]) {
            assert(copy.top(i) == x);
            copy.pop(i);
        }
        assert(copy.empty(i));
        assert(heap.size(i) == (int)expected[i].size());
    }
    int n = 65536;
    for (int mode = 0; mode < 4; ++mode) {
        LeftistHeap<long long> balanced(n);
        vector<long long> values(n);
        for (int i = 0; i < n; ++i) {
            values[i] = mode == 0 ? i : mode == 1 ? -i : mode == 2 ? 7 : (i & 1 ? i : -i);
            balanced.push(i, values[i]);
            balanced.add_all(i, i % 3 - 1);
            values[i] += i % 3 - 1;
        }
        for (int width = 1; width < n; width *= 2)
            for (int i = 0; i < n; i += 2 * width) balanced.meld(i, i + width);
        sort(values.begin(), values.end());
        for (long long x : values) {
            assert(balanced.top(0) == x);
            balanced.pop(0);
        }
        for (int i = 0; i < n; ++i) assert(balanced.empty(i));
        for (int i = 0; i < 100000; ++i) {
            balanced.add_all(0, 999);
            balanced.push(0, i);
            balanced.add_all(0, -3);
            assert(balanced.top(0) == i - 3);
            balanced.pop(0);
        }
    }
}

void check_ids() {
    mt19937 rng(410);
    LeftistHeap<long long> heap(12);
    vector<multiset<pair<long long, int>>> expected(12);
    for (int step = 0; step < 30000; ++step) {
        int i = rng() % 12, j = rng() % 12, type = rng() % 5;
        long long value = int(rng() % 11) - 5;
        if (type <= 1) {
            int id = int(rng() % 201) - 100;
            heap.push(i, value, id);
            expected[i].insert({value, id});
        } else if (type == 2 && !expected[i].empty()) {
            heap.pop(i);
            expected[i].erase(expected[i].begin());
        } else if (type == 3) {
            heap.meld(i, j);
            if (i != j) expected[i].merge(expected[j]);
        } else {
            heap.add_all(i, value);
            multiset<pair<long long, int>> next;
            for (auto [x, id] : expected[i]) next.insert({x + value, id});
            expected[i].swap(next);
        }
        for (int k = 0; k < 12; ++k) {
            assert(heap.size(k) == (int)expected[k].size());
            assert(heap.empty(k) == expected[k].empty());
            if (!heap.empty(k)) {
                assert(heap.top_with_id(k) == *expected[k].begin());
                assert(heap.top(k) == expected[k].begin()->first);
            }
        }
    }
    auto copy = heap;
    for (int i = 0; i < 12; ++i) {
        for (auto value : expected[i]) {
            assert(copy.top_with_id(i) == value);
            copy.pop(i);
        }
        assert(copy.empty(i));
    }
    LeftistHeap<long long> recycled(2);
    recycled.push(0, 5, 9000);
    for (int id = 1000; id >= 0; --id) {
        recycled.push(1, 5, id);
        recycled.meld(0, 1);
        recycled.add_all(0, -7);
        assert(recycled.top_with_id(0) == make_pair(-2LL, id));
        recycled.pop(0);
        assert(recycled.top_with_id(0) == make_pair(-2LL, 9000));
        recycled.add_all(0, 7);
    }
}

struct Priority {
    long long value = 0;
    Priority() = default;
    Priority(const Priority &) = default;
    Priority &operator=(const Priority &) = default;
    Priority(Priority &&) = delete;
    Priority &operator=(Priority &&) = delete;
    explicit Priority(long long x) : value(x) {}
    bool operator<(const Priority &b) const { return value < b.value; }
    void operator+=(const Priority &b) { value += b.value; }
};

template<class T>
void check_limits() {
    T lo = numeric_limits<T>::lowest(), hi = numeric_limits<T>::max();
    LeftistHeap<T> heap(3);
    heap.add_all(0, hi);
    heap.push(0, hi, INT_MIN);
    heap.push(1, lo, INT_MAX);
    heap.push(1, lo, INT_MIN);
    heap.meld(0, 1);
    heap.meld(2, 0);
    assert(heap.empty(1) && heap.empty(0) && heap.size(2) == 3);
    assert(heap.top_with_id(2) == make_pair(lo, INT_MIN));
    heap.pop(2);
    assert(heap.top_with_id(2) == make_pair(lo, INT_MAX));
    heap.pop(2);
    assert(heap.top_with_id(2) == make_pair(hi, INT_MIN));
    heap.pop(2);
    heap.push(2, T(0));
    heap.push(2, T(0));
    heap.add_all(2, hi);
    for (int i = 0; i < 2; ++i) {
        assert(heap.top(2) == hi);
        heap.pop(2);
    }
    assert(heap.empty(2));
}

void check_priority() {
    LeftistHeap<Priority> heap(2);
    for (int i = 0; i < 4096; ++i) heap.push(i % 2, Priority(i % 2), i);
    heap.add_all(0, Priority(1));
    heap.add_all(1, Priority(2));
    heap.add_all(1, Priority(-2));
    heap.meld(0, 1);
    heap.add_all(0, Priority(-7));
    auto copy = heap;
    for (int i = 0; i < 4096; ++i) {
        auto best = copy.top_with_id(0);
        assert(best.first.value == -6 && best.second == i);
        copy.pop(0);
    }
    assert(copy.empty(0) && heap.size(0) == 4096);
    assert(heap.top(0).value == -6);
    heap.push(1, Priority(4));
    heap.add_all(1, Priority(-5));
    heap.push(1, Priority(3));
    heap.pop(1);
    assert(heap.top(1).value == 3);
}

int main() {
    LeftistHeap<int> empty(0);
    check_limits<signed char>();
    check_limits<unsigned char>();
    check_limits<short>();
    check_limits<unsigned short>();
    check_limits<int>();
    check_limits<unsigned>();
    check_limits<long long>();
    check_limits<unsigned long long>();
    check_priority();
    self_check();
    check_ids();
}
