#define PROBLEM "https://judge.yosupo.jp/problem/tetration_mod"
#include <cassert>
#include <limits>
#include <vector>
using std::vector;
using ll = long long;
using ull = unsigned long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../math/modular_equation/tetration.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int t;
    sc.read(t);
    while (t--) {
        int a, b, m;
        sc.read(a, b, m);
        pr.puts(tetration(a, b, m));
    }
    return 0;
}
