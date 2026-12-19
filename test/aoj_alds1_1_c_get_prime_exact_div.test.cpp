#define PROBLEM "http://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ALDS1_1_C"

#include <cassert>
#include <cstdint>
#include <vector>
using namespace std;
using uint = unsigned;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../math/prime/get_prime_exact_div.cpp"

bool is_prime_number(uint x, const vector<ExactDiv<uint>> &primes) {
    if (x < 2) return false;
    for (auto &&p : primes) {
        if (1ULL * p.val * p.val > x) break;
        if (p.divide(x)) return false;
    }
    return true;
}

int main() {
    Scanner sc;
    Printer pr;

    int n;
    sc.read(n);
    auto primes = get_prime_exact_div(100000);
    int ans = 0;
    while (n--) {
        uint x;
        sc.read(x);
        ans += is_prime_number(x, primes);
    }
    pr.puts(ans);
    return 0;
}
