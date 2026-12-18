#define PROBLEM "https://judge.yosupo.jp/problem/many_aplusb"

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
using namespace std;
#include "../util/basic/fastio.cpp"

int main() {
    Scanner in;
    Printer out;
    int t;
    in.read(t);
    while (t--) {
        long long a, b;
        in.read(a, b);
        out.puts(a + b);
    }
    return 0;
}
