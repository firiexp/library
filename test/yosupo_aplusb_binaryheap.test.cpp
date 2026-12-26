#define STANDALONE

#include <bits/stdc++.h>

#include "../datastructure/heap/binaryheap.cpp"
#include "../datastructure/heap/binaryheap.cpp"

template<class Compare>
inline void check_order(Compare comp) {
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

template<class T, class Compare>
inline void check_heap(Compare comp) {
    std::mt19937 rng(708111);
    for (int n : {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 15, 16, 17, 64, 127, 255, 256, 257, 1024, 2047, 2048, 2049, 4097}) {
        std::vector<T> v(n);
        auto next = [&] {
            if constexpr (std::is_same_v<T, bool>) return bool(rng() % 2);
            else return T(int(rng() % 5001) - 2500);
        };
        for (int i = 0; i < n; ++i) v[i] = next();
        std::priority_queue<T, std::vector<T>, Compare> ref(comp, v);
        BinaryHeap<T, Compare> h(v, comp);
        auto total = std::accumulate(v.begin(), v.end(), 0LL);
        auto check = [&] {
            assert(h.size() == ref.size());
            assert(h.empty() == ref.empty());
            assert(h.sum() == total);
            if (!ref.empty()) assert(h.top() == ref.top());
        };
        check();
        for (int step = 0; step < 2 * n + 41; ++step) {
            if (!ref.empty() && rng() % 2) {
                total -= static_cast<long long>(ref.top());
                ref.pop();
                h.pop();
            } else {
                T x = next();
                total += static_cast<long long>(x);
                ref.push(x);
                h.push(x);
            }
            check();
        }
        heap_detail::QuaternaryHeap<T, Compare> k(v, comp);
        std::priority_queue<T, std::vector<T>, Compare> pq(comp, v);
        for (int i = 0; n && i < 2000; ++i) {
            assert(k.top() == pq.top());
            T x = i % 8 ? next() : k.top();
            k.replace_top(x);
            pq.pop();
            pq.push(x);
        }
        while (!pq.empty()) {
            assert(k.top() == pq.top());
            k.pop();
            pq.pop();
        }
        auto copy = std::move(h);
        h.clear();
        h.push(T(1));
        assert(h.top() == T(1) && h.sum() == 1);
        h = std::move(copy);
        check();
        while (!ref.empty()) {
            total -= static_cast<long long>(ref.top());
            h.pop();
            ref.pop();
            check();
        }
    }
}

struct Sum {
    std::shared_ptr<int> value;
    Sum() = default;
    explicit Sum(int x) : value(std::make_shared<int>(x)) {}
    Sum &operator+=(const Sum &x) {
        value = std::make_shared<int>((value ? *value : 0) + *x.value);
        return *this;
    }
    Sum &operator-=(const Sum &x) {
        value = std::make_shared<int>(*value - *x.value);
        return *this;
    }
};

inline void check_reset() {
    BinaryHeap<int, std::less<int>, Sum> h({3, 9});
    std::weak_ptr<int> w = h.sum().value;
    assert(!w.expired() && *w.lock() == 12);
    h.clear();
    assert(w.expired() && !h.sum().value);
    h.push(-5);
    assert(*h.sum().value == -5);
    h.pop();
    assert(!h.sum().value);
}

inline void check_replace() {
    using P = std::unique_ptr<int>;
    auto comp = [](const P &a, const P &b) { return *a < *b; };
    heap_detail::QuaternaryHeap<P, decltype(comp)> h({}, comp);
    std::multiset<int> ref;
    std::mt19937 rng(1221);
    for (int i = 0; i < 25000; ++i) {
        int x = int(rng() % 125);
        if (ref.empty() || i % 4 == 0) {
            h.push(std::make_unique<int>(x));
        } else {
            if (i % 7 == 0) x = *ref.rbegin();
            h.replace_top(std::make_unique<int>(x));
            ref.erase(std::prev(ref.end()));
        }
        ref.insert(x);
        assert(*h.top() == *ref.rbegin() && h.size() == ref.size());
    }
    std::multiset<int> all;
    for (const auto &p : h.values()) all.insert(*p);
    assert(all == ref);
    for (auto it = ref.rbegin(); it != ref.rend(); ++it) {
        assert(*h.top() == *it);
        h.pop();
    }
    assert(h.empty());
}

int main() {
    check_reset();
    check_replace();
    check_heap<int>(std::less<int>{});
    check_heap<long long>(std::greater<long long>{});
    check_heap<bool>(std::less<bool>{});
    check_order(std::less<int>{});
    check_order(std::greater<int>{});
    int pivot = 7;
    check_order([pivot](int a, int b) {
        return std::abs(a - pivot) < std::abs(b - pivot)
            || (std::abs(a - pivot) == std::abs(b - pivot) && a < b);
    });

#ifdef __SIZEOF_INT128__
    check_heap<__int128>(std::less<__int128>{});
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
#endif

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
