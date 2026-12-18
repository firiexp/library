#define PROBLEM "https://judge.yosupo.jp/problem/primitive_root"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <numeric>
#include <random>
#include <vector>

static const int MOD = 1000000007;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../math/modular_equation/primitive_root.cpp"

int main() {
    Scanner in;
    Printer out;
    int q;
    in.read(q);
    while (q--) {
        ll p;
        in.read(p);
        out.puts(primitive_root(p));
    }
    return 0;
}
