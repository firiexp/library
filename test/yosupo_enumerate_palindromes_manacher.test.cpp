#define PROBLEM "https://judge.yosupo.jp/problem/enumerate_palindromes"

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
#include "../string/palindrome/manacher.cpp"

int main() {
    Scanner sc;
    Printer pr;

    string s;
    sc.read(s);
    PalindromeRadii radii(s);
    for (int i = 0; i < (int)s.size(); ++i) {
        if (i) {
            pr.print(' ');
            pr.print(2 * radii.even[i]);
            pr.print(' ');
        }
        pr.print(2 * radii.odd[i] - 1);
    }
    pr.puts();
    return 0;
}
