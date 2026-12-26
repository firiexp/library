#define PROBLEM "https://judge.yosupo.jp/problem/sum_of_floor_of_linear"

#include <algorithm>
#include <cassert>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>
using ll = long long;
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../math/integer/floor_sum.cpp"

int main() {
    Scanner in;
    Printer out;

    int t;
    in.read(t);
    while (t--) {
        ll n, m, a, b;
        in.read(n, m, a, b);
        out.puts(floor_sum(n, m, a, b));
    }
    return 0;
}
