#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../math/modular/modint_base.cpp"
#include "../math/convolution/subset_convolution.cpp"
#include "../math/convolution/set_power_series.cpp"

template<class T>
void check(const vector<ll> &f, const vector<ll> &exponential, const vector<ll> &logarithm) {
    vector<T> input(f.begin(), f.end());
    auto exp = set_power_series_exp(input);
    assert(exp == vector<T>(exponential.begin(), exponential.end()));
    assert(set_power_series_log(exp) == input);
    input[0] = 1;
    auto log = set_power_series_log(input);
    assert(log == vector<T>(logarithm.begin(), logarithm.end()));
    assert(set_power_series_exp(log) == input);
}

template<unsigned Mod>
void check_ranked() {
    using M = modint<Mod>;
    mt19937 rng(Mod);
    for (int bits : {6, 7, 8, 9, 12}) {
        int n = 1 << bits;
        vector<M> f(n), exp(n), log(n);
        exp[0] = 1;
        for (int s = 1; s < n; ++s) {
            f[s] = bits == 9 ? M(-1) : M(rng());
            int rest = s & (s - 1);
            exp[s] = log[s] = f[s];
            for (int t = rest; t; t = (t - 1) & rest) {
                exp[s] += f[s ^ t] * exp[t];
                log[s] -= log[s ^ t] * f[t];
            }
        }
        assert(set_power_series_exp(f) == exp);
        assert(set_power_series_log(exp) == f);
        f[0] = 1;
        assert(set_power_series_log(f) == log);
        assert(set_power_series_exp(log) == f);
    }
}

int main() {
    check_ranked<1>();
    check_ranked<6>();
    check_ranked<998244353>();
    check_ranked<1000000007>();
    check_ranked<1U << 31>();
    mt19937 rng(566);
    for (int n = 0; n <= 7; ++n) {
        int size = 1 << n;
        for (int trial = 0; trial < 32; ++trial) {
            vector<ll> f(size), power(size), exponential(size), logarithm(size);
            for (int s = 1; s < size; ++s) f[s] = int(rng() % 7) - 3;
            power[0] = exponential[0] = 1;
            ll factorial = 1;
            for (int k = 1; k <= n; ++k) {
                vector<ll> next(size);
                factorial *= k;
                for (int s = 1; s < size; ++s) {
                    for (int t = s; t; t = (t - 1) & s) next[s] += f[t] * power[s ^ t];
                    exponential[s] += next[s] / factorial;
                    logarithm[s] += (k % 2 ? 1 : -1) * next[s] / k;
                }
                power = move(next);
            }
            check<ll>(f, exponential, logarithm);
            check<modint<6>>(f, exponential, logarithm);
        }
    }
}
