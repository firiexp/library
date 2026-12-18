#define PROBLEM "https://judge.yosupo.jp/problem/multiplication_of_hex_big_integers"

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
    auto to_upper_hex = [](string s) {
        for (char &c : s) {
            if ('a' <= c && c <= 'f') c = char(c - 'a' + 'A');
        }
        return s;
    };
    int t;
    sc.read(t);
    while (t--) {
        HexBigInteger x, y;
        sc.read(x, y);
        pr.puts(to_upper_hex((x * y).to_string(16)));
    }
    return 0;
}
