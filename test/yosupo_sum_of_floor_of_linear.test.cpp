#define PROBLEM "https://judge.yosupo.jp/problem/sum_of_floor_of_linear"
using ll = long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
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
