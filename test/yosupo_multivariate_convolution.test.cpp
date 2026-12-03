#define PROBLEM "https://judge.yosupo.jp/problem/multivariate_convolution"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../util/basic/fastio.cpp"
#include "../math/convolution/multivariate_convolution.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int k;
    sc.read(k);
    vector<int> shape(k);
    sc.read(shape);
    int n = accumulate(shape.begin(), shape.end(), 1, multiplies<int>());
    vector<mint> a(n), b(n);
    sc.read(a, b);
    pr.println(multivariate_convolution(shape, a, b));
}
