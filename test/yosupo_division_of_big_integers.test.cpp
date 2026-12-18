#define PROBLEM "https://judge.yosupo.jp/problem/division_of_big_integers"

#include <cassert>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <type_traits>
#include <vector>

#include <charconv>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../math/integer/biginteger.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int t;
    sc.read(t);
    while (t--) {
        BigInteger x, y;
        sc.read(x, y);
        auto qr = divmod(x, y);
        pr.puts(qr.first, qr.second);
    }
    return 0;
}
