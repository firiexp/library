#define PROBLEM "https://judge.yosupo.jp/problem/sqrt_mod"

#include <cstdio>
#include <cstring>
#include <cassert>
#include <string>
#include <type_traits>

#include <charconv>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../math/modular_equation/mod_sqrt.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int t;
    sc.read(t);
    while (t--) {
        long long y, p;
        sc.read(y, p);
        pr.puts(mod_sqrt(y, p));
    }
    return 0;
}
