#define PROBLEM "https://judge.yosupo.jp/problem/sum_of_multiplicative_function"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../util/basic/fastio.cpp"
#include "../math/modular/modint_base.cpp"
#include "../math/multiplicative/min25_sieve.cpp"

using mint = modint<469762049>;

int main() {
    Scanner sc;
    Printer pr;
    int t;
    sc.read(t);
    while (t--) {
        long long n;
        int a, b;
        sc.read(n, a, b);
        Min25Sieve<mint> sieve(n);
        auto g = sieve.prime_sum([](long long x) { return mint(x); });
        auto h = sieve.prime_sum([](long long x) { return mint(x) * (x + 1) / 2; });
        for (size_t i = 0; i < g.size(); ++i) g[i] = g[i] * a + h[i] * b;
        auto ans = sieve.sum(move(g), [&](int p, int e) { return mint(a) * e + mint(b) * p; });
        pr.println(ans.val);
    }
}
