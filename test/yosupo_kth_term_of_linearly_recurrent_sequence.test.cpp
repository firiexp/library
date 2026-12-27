#define PROBLEM "https://judge.yosupo.jp/problem/kth_term_of_linearly_recurrent_sequence"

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
#include "../fps/recurrence/linear_recurrence.cpp"

int main() {
    Scanner in;
    Printer out;
    int d;
    ll n;
    in.read(d, n);
    vector<mint> a(d), c(d);
    in.read(a, c);
    out.puts(linear_recurrence(a, c, n));
}
