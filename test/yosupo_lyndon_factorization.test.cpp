#define PROBLEM "https://judge.yosupo.jp/problem/lyndon_factorization"

#include <algorithm>
#include <cassert>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <system_error>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../string/suffix/lyndon_factorization.cpp"

int main() {
    Scanner sc;
    Printer pr;

    string s;
    sc.read(s);
    auto seg = lyndon_factorization(s);
    pr.print(0);
    for (auto &&p : seg) {
        pr.print(' ');
        pr.print(p.second);
    }
    pr.puts();
    return 0;
}
