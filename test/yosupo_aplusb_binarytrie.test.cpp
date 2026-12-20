#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

using ll = long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../datastructure/ordered_set/binarytrie.cpp"

constexpr int B = 8;
constexpr unsigned MASK = (1u << B) - 1;

int total_size(const vector<int> &freq) {
    return accumulate(freq.begin(), freq.end(), 0);
}

vector<unsigned> expand(const vector<int> &freq) {
    vector<unsigned> res;
    res.reserve(total_size(freq));
    for (unsigned x = 0; x <= MASK; ++x) {
        for (int k = 0; k < freq[x]; ++k) res.push_back(x);
    }
    return res;
}

void xor_freq(vector<int> &freq, unsigned mask) {
    vector<int> next(freq.size());
    for (unsigned x = 0; x < freq.size(); ++x) next[x ^ mask] = freq[x];
    freq.swap(next);
}

unsigned brute_xor_min(const vector<int> &freq, unsigned x) {
    unsigned best = MASK;
    bool found = false;
    for (unsigned a = 0; a <= MASK; ++a) {
        if (freq[a] == 0) continue;
        unsigned cur = a ^ x;
        if (!found || cur < best) {
            best = cur;
            found = true;
        }
    }
    return best;
}

unsigned brute_min_element(const vector<int> &freq, unsigned x) {
    unsigned best_xor = MASK;
    unsigned best_val = 0;
    bool found = false;
    for (unsigned a = 0; a <= MASK; ++a) {
        if (freq[a] == 0) continue;
        unsigned cur = a ^ x;
        if (!found || cur < best_xor) {
            best_xor = cur;
            best_val = a;
            found = true;
        }
    }
    return best_val;
}

unsigned brute_max_element(const vector<int> &freq, unsigned x) {
    unsigned best_xor = 0;
    unsigned best_val = 0;
    bool found = false;
    for (unsigned a = 0; a <= MASK; ++a) {
        if (freq[a] == 0) continue;
        unsigned cur = a ^ x;
        if (!found || cur > best_xor) {
            best_xor = cur;
            best_val = a;
            found = true;
        }
    }
    return best_val;
}

void verify_state(const Binarytrie<unsigned, B> &trie, const vector<int> &freq, mt19937 &rng) {
    int sz = total_size(freq);
    assert(trie.size() == sz);
    assert(trie.empty() == (sz == 0));

    for (unsigned x = 0; x <= MASK; ++x) {
        assert(trie.count(x) == freq[x]);
        assert(trie.contains(x) == (freq[x] > 0));
    }

    if (sz == 0) return;
    for (int rep = 0; rep < 64; ++rep) {
        unsigned x = rng() & MASK;
        assert(trie.xor_min(x) == brute_xor_min(freq, x));
        assert(trie.min_element(x) == brute_min_element(freq, x));
        assert(trie.max_element(x) == brute_max_element(freq, x));
    }
}

template<class T, size_t X>
void verify_order(const Binarytrie<T, X> &trie, vector<T> values, T mask, const vector<T> &bounds) {
    sort(values.begin(), values.end(), [mask](T a, T b) { return (a ^ mask) < (b ^ mask); });
    for (int k = 0; k < (int)values.size(); ++k) assert(trie.kth_element(k, mask) == values[k]);
    if (!values.empty()) {
        assert(trie.kth_element(0, mask) == trie.min_element(mask));
        assert(trie.kth_element(trie.size() - 1, mask) == trie.max_element(mask));
    }
    for (T bound : bounds) {
        int expected = count_if(values.begin(), values.end(), [=](T x) { return (x ^ mask) < bound; });
        assert(trie.count_less(bound, mask) == expected);
        if (mask == 0) assert(trie.count_less(bound) == expected);
    }
    if (mask == 0) {
        for (int k = 0; k < (int)values.size(); ++k) assert(trie.kth_element(k) == values[k]);
    }
}

void order_check() {
    mt19937 rng(208);
    Binarytrie<unsigned, B> trie;
    vector<int> freq(1 << B);
    vector<unsigned> bounds(1 << B);
    iota(bounds.begin(), bounds.end(), 0);
    for (int step = 0; step < 2000; ++step) {
        if (step % 100 == 0) {
            for (unsigned x : bounds) {
                bool erased = trie.erase(x, freq[x]);
                assert(erased);
            }
            fill(freq.begin(), freq.end(), 0);
        } else {
            unsigned x = rng() & MASK;
            int k = rng() % 4;
            int op = rng() % 3;
            if (op == 0) {
                trie.add(x, k);
                freq[x] += k;
            } else if (op == 1) {
                bool ok = trie.erase(x, k);
                assert(ok == (freq[x] >= k));
                if (ok) freq[x] -= k;
            } else {
                trie.xor_all(x);
                xor_freq(freq, x);
            }
        }
        auto values = expand(freq);
        for (unsigned mask : {0u, MASK, unsigned(rng()) & MASK}) verify_order(trie, values, mask, bounds);
    }
}

void wide_order_check(bool sorted_build) {
    using U = uint64_t;
    using WideTrie = Binarytrie<U, 64>;
    U high = U(1) << 63;
    vector<U> values = {0, 0, 1, high - 1, high, high, high + 1, ~U(0)};
    vector<U> wide_bounds = values;
    wide_bounds.push_back(2);
    const auto input = values;
    auto wide = sorted_build ? WideTrie::from_sorted(input) : WideTrie(input);
    assert(input == values);
    for (U update : {U(0), high, ~U(0), ~U(0), high}) {
        wide.xor_all(update);
        for (U &x : values) x ^= update;
        for (U x : values) assert(wide.count(x) == count(values.begin(), values.end(), x));
        for (U mask : {U(0), U(1), high, ~U(0)}) {
            verify_order(wide, values, mask, wide_bounds);
            U expected = ~U(0);
            for (U x : values) expected = min(expected, x ^ mask);
            assert(wide.xor_min(mask) == expected);
        }
    }
    assert(wide.count_less(~U(0)) == (int)values.size() - 1);
    using SignedTrie = Binarytrie<int, 31>;
    vector<int> signed_values = {0, 1, INT_MAX, INT_MAX};
    auto signed_trie = sorted_build ? SignedTrie::from_sorted(signed_values) : SignedTrie(signed_values);
    verify_order(signed_trie, signed_values, INT_MAX, vector<int>{0, 1, INT_MAX});
    signed_trie.xor_all(INT_MAX);
    verify_order(signed_trie, vector<int>{INT_MAX, INT_MAX - 1, 0, 0}, INT_MAX, vector<int>{0, 1, INT_MAX});
}

void count_limit_check() {
    auto trie = Binarytrie<unsigned, 30>::from_sorted({0, 0, 1});
    trie.add(0, INT_MAX - 3);
    assert(trie.size() == INT_MAX && trie.count_less(1) == INT_MAX - 1);
    assert(trie.kth_element(INT_MAX - 2) == 0 && trie.kth_element(INT_MAX - 1) == 1);
    bool erased = trie.erase(0, INT_MAX - 1);
    assert(erased && trie.size() == 1 && trie.count(1) == 1);
}

void xor_all_check() {
    mt19937 rng(404);
    Binarytrie<unsigned, B> trie;
    vector<int> freq(1 << B);
    trie.xor_all(MASK);
    trie.reserve(10);
    trie.add(1, 3);
    freq[1] = 3;
    verify_state(trie, freq, rng);
    size_t nodes = trie.nodes.size();
    for (unsigned mask : {MASK, MASK, 0u, 3u}) {
        trie.xor_all(mask);
        xor_freq(freq, mask);
        assert(trie.nodes.size() == nodes);
        verify_state(trie, freq, rng);
    }
    bool erased = trie.erase(2, 4);
    assert(!erased && trie.count(2) == 3);
    auto copied = trie;
    trie.xor_all(MASK);
    verify_state(copied, freq, rng);
    erased = copied.erase(2, 3);
    assert(erased && copied.empty());
    copied.xor_all(MASK);
    copied.add(7, 2);
    assert(copied.count(7) == 2 && copied.nodes.size() == nodes);
    Binarytrie<unsigned, B> assigned;
    assigned = copied;
    auto moved = move(assigned);
    assert(moved.count(7) == 2);
}

void self_check() {
    mt19937 rng(0);
    Binarytrie<unsigned, 30> churn;
    churn.add(123, 0);
    bool ok = churn.erase(456, 0);
    assert(ok);
    assert(churn.nodes.size() == 1 && churn.empty());
    for (int i = 0; i < 500000; ++i) {
        unsigned x = rng() & ((1u << 30) - 1);
        churn.xor_all(rng() & ((1u << 30) - 1));
        churn.add(x, 3);
        unsigned mask = rng() & ((1u << 30) - 1);
        churn.xor_all(mask);
        x ^= mask;
        assert(churn.xor_min(x ^ 123) == 123);
        ok = churn.erase(x, 4);
        assert(!ok);
        assert(churn.count(x) == 3);
        ok = churn.erase(x, 2);
        assert(ok);
        assert(churn.count(x) == 1);
        ok = churn.erase(x);
        assert(ok);
        assert(churn.empty() && churn.count(x) == 0);
        assert(churn.nodes.size() == 1 && churn.keys.size() == 1);
    }
    Binarytrie<unsigned, 30> window;
    multiset<unsigned> values;
    deque<unsigned> order;
    for (int i = 0; i < 10000; ++i) {
        unsigned x = rng() & ((1u << 30) - 1);
        if (i % 3 == 0 && !order.empty()) x = order.back();
        window.add(x);
        order.push_back(x);
        values.insert(x);
        if (order.size() > 32) {
            unsigned y = order.front();
            order.pop_front();
            ok = window.erase(y);
            assert(ok);
            values.erase(values.find(y));
        }
        unsigned q = rng() & ((1u << 30) - 1), expected = ~0u;
        for (unsigned y : values) expected = min(expected, y ^ q);
        assert(window.xor_min(q) == expected);
        assert(window.nodes.size() <= 33 && window.forks.size() <= 33 && window.keys.size() <= 33);
        assert(window.size() == int(values.size()));
    }
    auto copied = window;
    while (!order.empty()) {
        ok = copied.erase(order.front());
        assert(ok);
        order.pop_front();
    }
    assert(copied.empty() && !window.empty());
    for (int tc = 0; tc < 200; ++tc) {
        int n = rng() % 40;
        vector<unsigned> init(n);
        vector<int> freq(1 << B, 0);
        for (unsigned &x : init) {
            x = rng() & MASK;
            ++freq[x];
        }

        Binarytrie<unsigned, B> trie(init);
        verify_state(trie, freq, rng);

        Binarytrie<unsigned, B> reserved;
        reserved.reserve(n + 200);
        for (unsigned x : init) reserved.add(x);
        verify_state(reserved, freq, rng);

        for (int step = 0; step < 200; ++step) {
            int op = rng() % 6;
            unsigned x = rng() & MASK;
            int k = rng() % 4;

            if (op <= 1) {
                trie.add(x, k);
                freq[x] += k;
            } else if (op == 2) {
                bool ok = trie.erase(x, k);
                bool can = freq[x] >= k;
                assert(ok == can);
                if (can) freq[x] -= k;
            } else if (op == 3) {
                auto cur = expand(freq);
                trie = Binarytrie<unsigned, B>::from_sorted(cur);
                verify_order(trie, cur, unsigned(step) & MASK, {0, x, MASK});
            } else if (op == 4) {
                trie.xor_all(x);
                xor_freq(freq, x);
            } else {
                assert(trie.count(x) == freq[x]);
                assert(trie.contains(x) == (freq[x] > 0));
            }

            verify_state(trie, freq, rng);
        }
    }
}

void reserve_check() {
    Binarytrie<unsigned, 3> trie;
    size_t original_capacity = trie.nodes.capacity();
    trie.reserve(0);
    trie.reserve(-1);
    assert(trie.nodes.capacity() == original_capacity);
    trie.reserve(INT_MAX);
    size_t capacity = trie.nodes.capacity();
    for (unsigned x = 0; x < 8; ++x) trie.add(x);
    assert(trie.nodes.size() == 2 && trie.keys.size() == 8 && trie.nodes.capacity() == capacity);

    Binarytrie<unsigned, 5> odd;
    odd.reserve(9);
    capacity = odd.nodes.capacity();
    auto fork_capacity = odd.forks.capacity(), key_capacity = odd.keys.capacity();
    for (unsigned x = 0; x < 32; x += 4) odd.add(x);
    odd.add(31);
    assert(odd.nodes.size() == 3 && odd.keys.size() == 9 && odd.nodes.capacity() == capacity);
    odd.xor_all(31);
    assert(odd.min_element() == 0 && odd.max_element() == 31);
    assert(odd.kth_element(1) == 3 && odd.count_less(4) == 2);
    bool erased = odd.erase(0);
    assert(erased && odd.xor_min(0) == 3);
    odd.add(2);
    assert(odd.nodes.size() == 3 && odd.keys.size() == 9 && odd.nodes.capacity() == capacity);

    assert(odd.forks.capacity() == fork_capacity && odd.keys.capacity() == key_capacity);

    Binarytrie<uint64_t, 64> wide;
    uint64_t high = uint64_t(1) << 63;
    wide.add(0);
    wide.reserve(2);
    capacity = wide.nodes.capacity();
    wide.add(high);
    wide.add(high >> 1);
    assert(wide.nodes.capacity() == capacity && wide.kth_element(2) == high);

    Binarytrie<unsigned, 0> zero;
    capacity = zero.nodes.capacity();
    zero.reserve(INT_MAX);
    zero.add(0);
    assert(zero.nodes.capacity() == capacity && zero.count(0) == 1);
}

void compressed_check() {
    using U = uint64_t;
    mt19937_64 rng(6911);
    Binarytrie<U, 64> trie;
    vector<U> values;
    for (int step = 0; step < 3000; ++step) {
        U x = rng();
        if (!values.empty() && step % 3) x = values[rng() % values.size()] ^ (U(1) << (rng() % 64));
        if (values.empty() || (values.size() < 64 && rng() % 2)) {
            trie.add(x, 2);
            values.insert(values.end(), 2, x);
        } else {
            U y = values[rng() % values.size()];
            bool erased = trie.erase(y, 2);
            assert(erased);
            for (int i = 0; i < 2; ++i) values.erase(find(values.begin(), values.end(), y));
        }
        U mask = rng();
        trie.xor_all(mask);
        for (auto &v : values) v ^= mask;
        assert(trie.count(x) == count(values.begin(), values.end(), x));
        verify_order(trie, values, U(rng()), {0, x, mask, ~U(0)});
        assert(trie.nodes.size() <= 32 && trie.forks.size() <= 32 && trie.keys.size() <= 32);
    }
    Binarytrie<U, 64> path;
    vector<U> powers{0};
    path.add(0);
    for (int i = 0; i < 64; i += 4) {
        powers.push_back(U(1) << i);
        path.add(powers.back());
    }
    assert(path.forks.size() == powers.size());
    for (int i = 0; i < 64; i += 4) {
        U x = U(2) << i;
        path.add(x);
        powers.push_back(x);
        verify_order(path, powers, ~U(0), powers);
        bool erased = path.erase(x);
        assert(erased);
        powers.pop_back();
    }
    while (!powers.empty()) {
        bool erased = path.erase(powers.back());
        assert(erased);
        powers.pop_back();
        verify_order(path, powers, U(1), powers);
    }
    Binarytrie<long long, 63> high({0, 1, LLONG_MAX - 1, LLONG_MAX});
    verify_order(high, {0, 1, LLONG_MAX - 1, LLONG_MAX}, LLONG_MAX, {0, 1, 2, LLONG_MAX});
}

int main() {
    compressed_check();
    reserve_check();
    count_limit_check();
    xor_all_check();
    order_check();
    wide_order_check(false);
    wide_order_check(true);
    self_check();

}
