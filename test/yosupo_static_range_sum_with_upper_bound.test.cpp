#define PROBLEM "https://judge.yosupo.jp/problem/static_range_sum_with_upper_bound"

#include <algorithm>
#include <cassert>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;

#include "../datastructure/wavelet_matrix/weighted_wavelet_matrix.cpp"
#include "../util/basic/fastio.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, q;
    in.read(n);
    in.read(q);
    vector<long long> a(n);
    for (int i = 0; i < n; ++i) in.read(a[i]);

    WeightedWaveletMatrix<long long, long long> wm(a, a);
    while (q--) {
        int l, r;
        long long x;
        in.read(l);
        in.read(r);
        in.read(x);
        auto res = wm.count_sum_less_equal(l, r, x);
        out.puts(res.count, res.sum);
    }
    return 0;
}
