#define PROBLEM "https://judge.yosupo.jp/problem/kth_term_of_linearly_recurrent_sequence"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../util/basic/fastio.cpp"
#include "../fps/internal/poly.cpp"
#include "../fps/recurrence/fastkitamasa.cpp"

int main() {
    Scanner in;
    Printer out;
    int d;
    long long n;
    in.read(d, n);
    vector<mint> a(d);
    poly f(d + 1);
    for (auto &x : a) {
        int value;
        in.read(value);
        x = value;
    }
    for (int i = 0; i < d; ++i) {
        int value;
        in.read(value);
        f[d - 1 - i] = -mint(value);
    }
    f[d] = 1;
    auto coefficients = FastKitamasa(std::move(f)).kitamasa(n);
    mint answer = 0;
    for (int i = 0; i < d; ++i) answer += coefficients[i] * a[i];
    out.puts(answer.val);
}
