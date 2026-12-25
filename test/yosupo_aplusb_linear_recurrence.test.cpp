#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../util/basic/fastio.cpp"
#include "../fps/recurrence/linear_recurrence.cpp"
#include "../fps/recurrence/linear_recurrence_range.cpp"

void self_check() {
    mt19937 random(214);
    for (int size : {1, 2, 3, 16, 63, 128}) {
        vector<mint> a(size);
        for (int n = 0; n < size; ++n) assert(linear_recurrence(a, n) == mint(0));
        for (auto &x : a) x = random() % ntt_mod;
        const auto original = a;
        for (int n = 0; n < size; ++n) assert(linear_recurrence(a, n) == a[n]);
        auto c = berlekamp_massey(a);
        for (ll n : {(ll)size, (ll)size + 1, LLONG_MAX}) {
            assert(linear_recurrence(a, n) == linear_recurrence(a, c, n));
        }
        assert(a == original);
    }
    for (ll n : {0LL, 1LL, LLONG_MAX}) {
        assert(linear_recurrence(vector<mint>{}, n) == mint(0));
        assert(linear_recurrence(vector<mint>(8), n) == mint(0));
    }
    for (int k : {1, 2, 7, 16}) {
        vector<mint> c(k), sequence(128);
        for (auto &x : c) x = random() % ntt_mod;
        for (int i = 0; i < k; ++i) sequence[i] = random() % ntt_mod;
        for (int i = k; i < (int)sequence.size(); ++i) {
            for (int j = 0; j < k; ++j) sequence[i] += c[j] * sequence[i - j - 1];
        }
        vector<mint> initial(sequence.begin(), sequence.begin() + 2 * k);
        for (int n = 0; n < (int)sequence.size(); ++n) {
            assert(linear_recurrence(initial, n) == sequence[n]);
        }
    }
    for (int k : {1, 2, 17, 63, 64, 65, 128}) {
        vector<mint> a(k), c(k);
        for (auto &x : a) x = random() % ntt_mod;
        for (auto &x : c) x = random() % ntt_mod;
        for (int trial = 0; trial < 2; ++trial) {
            if (trial) c.back() = 0;
            vector<mint> seq = a;
            for (int i = k; i < 600; ++i) {
                mint next = 0;
                for (int j = 0; j < k; ++j) next += c[j] * seq[i - 1 - j];
                seq.push_back(next);
            }
            for (int s : {0, k - 1, k, 300}) {
                for (int m : {0, 1, k, 257}) {
                    auto block = linear_recurrence_range(a, c, s, m);
                    assert(equal(block.begin(), block.end(), seq.begin() + s, seq.begin() + s + m));
                }
            }
            ll s = 1000000000000000000LL;
            auto block = linear_recurrence_range(a, c, s, 32);
            for (int j = 0; j < 32; ++j) assert(block[j] == linear_recurrence(a, c, s + j));
        }
    }
    for (int k : {1, 2, 8, 16, 18, 19, 31, 32, 33, 63, 64, 65, 129, 255, 256, 257, 513, 1024, 1025}) {
        vector<mint> a(k), c(k);
        for (auto &x : a) x = random() % ntt_mod;
        for (auto &x : c) x = random() % ntt_mod;
        if (k % 2) c.back() = 0;
        vector<mint> seq = a;
        seq.resize(11 * k + 65);
        for (int i = k; i < (int)seq.size(); ++i) {
            for (int j = 0; j < k; ++j) seq[i] += seq[i - 1 - j] * c[j];
        }
        for (int s : {0, k / 2, k - 1, k, k + 1, 2 * k}) {
            for (int m : {0, 1, 2, 16, 17, 32, 33, k, k + 1, 3 * k, 8 * k, 8 * k + 1}) {
                auto got = linear_recurrence_range(a, c, s, m);
                assert(equal(got.begin(), got.end(), seq.begin() + s, seq.begin() + s + m));
            }
        }
        fill(c.begin(), c.end(), mint(0));
        c.back() = 1;
        for (int m : {1, k, 8 * k + 1}) {
            auto got = linear_recurrence_range(a, c, LLONG_MAX, m);
            assert((int)got.size() == m);
            for (int j = 0; j < m; ++j) assert(got[j] == a[(LLONG_MAX % k + j) % k]);
        }
    }
    vector<mint> all(18, ntt_mod - 1);
    auto many = linear_recurrence_range(all, all, 18, 5000);
    for (int i = 0; i < (int)many.size(); ++i) assert(many[i] == mint(i % 19 ? -1 : 18));
    for (int k : {1, 4, 31, 64, 127}) {
        vector<mint> c(k), initial(3 * k);
        c.back() = 1;
        for (int i = 0; i < (int)initial.size(); i += k) initial[i] = 9;
        for (ll n : {0LL, (ll)k, 3LL * k, LLONG_MAX}) {
            assert(linear_recurrence(initial, c, n) == mint(n % k ? 0 : 9));
            assert(linear_recurrence({9}, c, n) == mint(n % k ? 0 : 9));
            assert(linear_recurrence({}, c, n) == mint(0));
        }
    }
    auto last = linear_recurrence_range({7}, {3}, LLONG_MAX, 2);
    assert(last[0] == 7 * mint(3).pow(LLONG_MAX) && last[1] == last[0] * 3);
    vector<mint> geometric(32);
    geometric[0] = 7;
    for (int i = 1; i < (int)geometric.size(); ++i) geometric[i] = 3 * geometric[i - 1];
    assert(linear_recurrence(geometric, LLONG_MAX) == 7 * mint(3).pow(LLONG_MAX));
}

int main() {
    self_check();
}
