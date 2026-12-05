#define PROBLEM "https://judge.yosupo.jp/problem/zalgorithm"

#include <string>
#include <string_view>
#include <vector>
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../string/pattern_matching/z_algorithm.cpp"

int main() {
    Scanner sc;
    Printer pr;

    string s;
    sc.read(s);
    auto z = z_algorithm(s);
    for (int i = 0; i < (int)z.size(); ++i) {
        if (i) pr.print(' ');
        pr.print(z[i]);
    }
    pr.println();
    return 0;
}
