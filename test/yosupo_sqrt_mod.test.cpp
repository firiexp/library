#define PROBLEM "https://judge.yosupo.jp/problem/sqrt_mod"

#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <type_traits>

#include <charconv>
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
        pr.println(mod_sqrt(y, p));
    }
    return 0;
}
