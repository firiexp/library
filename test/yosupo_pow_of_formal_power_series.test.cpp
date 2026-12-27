#define PROBLEM "https://judge.yosupo.jp/problem/pow_of_formal_power_series"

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
#include "../fps/core/ntt.cpp"

int main() {
    Scanner in;
    Printer out;
    int n;
    ll m;
    in.read(n, m);
    poly f(n);
    in.read(f.v);
    poly g = f.pow(m, n);
    out.puts(g.v);
}
