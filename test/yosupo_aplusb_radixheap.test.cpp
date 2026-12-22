#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
#include "../util/basic/fastio.cpp"
#include "../datastructure/heap/radixheap.cpp"

struct Tracked {
    inline static int live = 0;
    int id;
    explicit Tracked(int id) : id(id) { ++live; }
    Tracked(const Tracked &other) : id(other.id) { ++live; }
    Tracked &operator=(const Tracked &) = default;
    ~Tracked() { --live; }
    bool operator<(const Tracked &other) const { return id < other.id; }
};

struct NonAssignable {
    inline static int live = 0;
    const int id;
    explicit NonAssignable(int id) : id(id) { ++live; }
    NonAssignable(const NonAssignable &other) : id(other.id) { ++live; }
    ~NonAssignable() { --live; }
};

template<class V>
void check_slide() {
    for (int width : {1, 2, 3, 31, 1024}) {
        RadixHeap<ll, V> q;
        for (int i = 0; i < width; ++i) q.emplace(0, V(i));
        for (int i = 0; i < 20000; ++i) {
            assert(q.top().first == 0 && q.top().second.id == i);
            q.pop();
            q.emplace(0, V(i + width));
            assert(q.size() == (size_t)width && !q.empty());
            assert(V::live <= 2 * width);
        }
        for (int i = 20000; i < 20000 + width; ++i) {
            assert(q.top().second.id == i);
            q.pop();
        }
        assert(q.empty() && q.size() == 0 && V::live == 0);
        for (ll key : {1LL, 2LL, 3LL, 1LL << 31, 1LL << 62, LLONG_MAX}) {
            q.emplace(key, V(7));
            assert(q.top().first == key && q.top().second.id == 7);
            q.pop();
            assert(q.empty() && V::live == 0);
        }
    }
}

template<class K>
void check_random() {
    mt19937_64 rng(74);
    RadixHeap<K, int> q;
    using Entry = pair<K, int>;
    priority_queue<Entry, vector<Entry>, greater<Entry>> expected;
    K last = 0;
    int next_id = 0;
    auto pop = [&] {
        assert(q.top() == expected.top());
        last = expected.top().first;
        expected.pop();
        q.pop();
    };
    for (int step = 0; step < 100000; ++step) {
        if (!expected.empty()) assert(q.top() == expected.top());
        if (expected.empty() || (expected.size() < 1024 && rng() % 2)) {
            K key = last + (rng() % 3 ? rng() % 10000 : 0);
            q.emplace(key, next_id);
            expected.emplace(key, next_id++);
        } else {
            pop();
        }
        assert(q.size() == expected.size() && q.empty() == expected.empty());
    }
    while (!q.empty()) pop();
    assert(expected.empty());
    q.emplace(numeric_limits<K>::max(), next_id);
    assert(q.top() == make_pair(numeric_limits<K>::max(), next_id));
    q.pop();
    assert(q.empty());
}

template<class K>
void check_width() {
    using Entry = pair<K, int>;
    constexpr K high = numeric_limits<K>::max();
    for (int bit = 0; bit < numeric_limits<K>::digits; ++bit) {
        K p = K(1ULL << bit);
        RadixHeap<K, int> q;
        vector<Entry> expected;
        auto add = [&](K x) {
            int id = expected.size();
            q.emplace(x, id);
            expected.emplace_back(x, id);
        };
        add(high);
        add(high);
        add(p);
        add(0);
        q.pop();
        expected.pop_back();
        for (int i = 0; i < 2; ++i) {
            add(p);
            add(p - 1);
            add(p + 1);
            add(high - p);
            add(high / 3);
            add(high);
        }
        sort(expected.begin(), expected.end());
        auto copy = q;
        for (const auto &e : expected) {
            assert(as_const(q).top() == e && copy.top() == e);
            q.pop();
            copy.pop();
        }
        assert(q.empty() && copy.empty());
        q.emplace(high, 17);
        assert(q.top() == Entry(high, 17));
        q.pop();
    }
}

void check_peek() {
    RadixHeap<unsigned long long, NonAssignable> q;
    for (int i = 0; i < 4096; ++i) {
        q.emplace(ULLONG_MAX - i, NonAssignable(i));
        assert(q.top().second.id == i);
    }
    for (int i = 0; i < 4096; ++i) q.emplace(0, NonAssignable(i));
    for (int i = 0; i < 4096; ++i) {
        assert(q.top().second.id == i);
        q.pop();
    }
    for (int i = 4095; i >= 0; --i) {
        assert(q.top().second.id == i);
        q.pop();
    }
    for (int i = 0; i < 4096; ++i) q.emplace(ULLONG_MAX, NonAssignable(i));
    for (int i = 0; i < 4096; ++i) {
        assert(q.top().second.id == i);
        q.pop();
    }
    assert(q.empty() && NonAssignable::live == 0);
}

int main() {
    for (bool peek : {false, true}) {
        RadixHeap<int, int> q;
        q.emplace(3, 0);
        q.emplace(12, 1);
        q.pop();
        if (peek) (void)q.top();
        q.emplace(7, 2);
        assert(q.top() == make_pair(7, 2));
        q.pop();
        assert(q.top() == make_pair(12, 1));
    }
    check_slide<Tracked>();
    check_slide<NonAssignable>();
    check_random<int>();
    check_random<ll>();
    check_random<unsigned>();
    check_random<unsigned long long>();
    check_width<signed char>();
    check_width<unsigned char>();
    check_width<short>();
    check_width<unsigned short>();
    check_width<int>();
    check_width<unsigned>();
    check_width<long>();
    check_width<unsigned long>();
    check_width<ll>();
    check_width<unsigned long long>();
    check_peek();
}
