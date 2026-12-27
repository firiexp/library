#define PROBLEM "https://judge.yosupo.jp/problem/shift_of_sampling_points_of_polynomial"

#include <algorithm>
#include <cassert>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <numeric>
#include <string>
#include <system_error>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../util/basic/fastio.cpp"
#include "../fps/evaluation/sample_point_shift.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, m, c;
    in.read(n, m, c);
    vector<mint> ys(n);
    for (int i = 0; i < n; ++i) {
        int x;
        in.read(x);
        ys[i] = x;
    }
    vector<mint> ans = sample_point_shift(ys, mint(c), m);
    for (int i = 0; i < m; ++i) {
        if (i) out.print(' ');
        out.print(ans[i].val);
    }
    out.puts();
    return 0;
}
