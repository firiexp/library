#define PROBLEM "https://judge.yosupo.jp/problem/primitive_root"

#include <algorithm>
#include <cassert>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <numeric>
#include <random>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;
using ull = unsigned long long;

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
