#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../util/basic/fastio.cpp"
#include "../fps/recurrence/linear_recurrence.cpp"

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
