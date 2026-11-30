#define PROBLEM "https://judge.yosupo.jp/problem/primality_test"

#include <cstdint>
#include <cassert>
#include <vector>

using ull = unsigned long long;
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../math/prime/miller_rabin.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int q;
    sc.read(q);
    while (q--) {
        ull n;
        sc.read(n);
        pr.println(miller_rabin(n) ? "Yes" : "No");
    }
    return 0;
}
