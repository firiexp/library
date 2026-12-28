#define PROBLEM "https://judge.yosupo.jp/problem/factorize"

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
using ull = unsigned long long;

#include "../util/basic/fastio.cpp"
#include "../math/prime/primefactor_ll.cpp"

int main() {
    Scanner in;
    Printer out;
    int q;
    in.read(q);
    while (q--) {
        ull a;
        in.read(a);
        auto fac = prime_factor(a);
        out.print((int)fac.size());
        if (fac.empty()) out.puts();
        else {
            out.print(' ');
            out.puts(fac);
        }
    }
    return 0;
}
