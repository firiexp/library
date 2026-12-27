#define PROBLEM "https://judge.yosupo.jp/problem/convolution_mod"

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
#include "../fps/internal/poly.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, m;
    in.read(n, m);
    poly a(n), b(m);
    in.read(a.v, b.v);
    a *= b;
    out.puts(a.v);
}
