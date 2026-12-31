#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../math/gf2/xor_basis_with_ids.cpp"

template<class T>
inline void check_result(const XorBasisWithIds<T> &basis, const map<int, make_unsigned_t<T>> &input, T value, bool expected) {
    using U = make_unsigned_t<T>;
    auto result = basis.representation(value);
    assert(result.has_value() == expected);
    if (!result) return;
    U actual = 0;
    set<int> used;
    for (int id : *result) {
        bool first = used.insert(id).second;
        assert(input.count(id) && first);
        actual ^= input.at(id);
    }
    assert(actual == static_cast<U>(value));
    if (value == 0) assert(result->empty());
}

inline void check(const vector<unsigned> &values) {
    XorBasisWithIds<unsigned> basis;
    map<int, unsigned> input;
    set<unsigned> reachable = {0};
    assert(basis.empty() && basis.size() == 0);
    check_result(basis, input, 0U, true);
    check_result(basis, input, 1U, false);
    int rank = 0;
    for (int i = 0; i < (int)values.size(); ++i) {
        unsigned x = values[i];
        int id = 3 * i - 7;
        input[id] = x;
        bool independent = !reachable.count(x);
        bool accepted = basis.add(x, id);
        assert(accepted == independent);
        rank += independent;
        auto before = reachable;
        for (unsigned value : before) reachable.insert(value ^ x);
        assert(basis.size() == rank && basis.empty() == (rank == 0));
        for (unsigned value = 0; value < 32; ++value)
            check_result(basis, input, value, reachable.count(value));
    }
}

template<class T>
inline void check_full_rank() {
    using U = make_unsigned_t<T>;
    constexpr int bits = numeric_limits<U>::digits;
    XorBasisWithIds<T> basis;
    map<int, U> input;
    vector<int> order(bits);
    iota(order.begin(), order.end(), 0);
    mt19937_64 rng(351);
    shuffle(order.begin(), order.end(), rng);
    for (int i : order) {
        U value = (U(1) << i) | ((U(1) << i) - 1);
        input[i - 20] = value;
        bool accepted = basis.add(static_cast<T>(value), i - 20);
        assert(accepted);
    }
    assert(basis.size() == bits);
    bool zero = basis.add(T(0), 1000);
    bool dependent = basis.add(T(-1), 1001);
    assert(!zero && !dependent);
    for (int i = 0; i < 1000; ++i) check_result(basis, input, static_cast<T>(rng()), true);
    check_result(basis, input, numeric_limits<T>::min(), true);
    check_result(basis, input, numeric_limits<T>::max(), true);
    check_result(basis, input, T(0), true);
}

inline void check_order() {
    using U = unsigned long long;
    mt19937_64 rng(392192);
    array<U, 64> values;
    for (int i = 0; i < 64; ++i) values[i] = 1ULL << i;
    for (int i = 0; i < 1000; ++i) {
        int j = rng() % 64, k = rng() % 64;
        if (j != k) values[j] ^= values[k];
    }
    XorBasisWithIds<U> basis;
    vector<int> ids;
    for (int i = 0; i < 64; ++i) {
        auto old = basis;
        ids.push_back(i % 2 ? INT_MIN + i : INT_MAX - i);
        bool accepted = basis.add(values[i], ids.back());
        assert(accepted && basis.size() == i + 1 && old.size() == i);
        assert(!old.representation(values[i]));
        for (int j = 0; j < 256; ++j) {
            U mask = j ? rng() : ~0ULL;
            U v = 0;
            vector<int> expected;
            for (int k = 0; k <= i; ++k) if ((mask >> k) & 1) {
                v ^= values[k];
                expected.push_back(ids[k]);
            }
            bool duplicate = basis.add(v, i * 256 + j);
            assert(!duplicate && basis.representation(v) == expected);
        }
    }
}

int main() {
    check_order();
    for (int n = 0, count = 1; n <= 5; ++n, count *= 4) {
        for (int mask = 0; mask < count; ++mask) {
            int x = mask;
            vector<unsigned> values(n);
            for (auto &value : values) {
                value = x % 4;
                x /= 4;
            }
            check(values);
        }
    }
    mt19937 rng(351);
    for (int tc = 0; tc < 400; ++tc) {
        vector<unsigned> values(rng() % 13);
        for (auto &x : values) x = rng() % 32;
        check(values);
    }
    check_full_rank<unsigned long long>();
    check_full_rank<long long>();
    check_full_rank<unsigned>();
    check_full_rank<int>();
    check_full_rank<unsigned short>();
    check_full_rank<short>();
    check_full_rank<unsigned char>();
    check_full_rank<signed char>();
    XorBasisWithIds<unsigned long long> sparse;
    bool high = sparse.add(1ULL << 63, 90);
    bool low = sparse.add(1, -7);
    bool dependent = sparse.add((1ULL << 63) | 1, 30);
    assert(high && low && !dependent);
    assert(sparse.representation((1ULL << 63) | 1) == optional<vector<int>>({90, -7}));
    assert(!sparse.representation(1ULL << 32));
    assert(sparse.representation(0)->empty());
}
