#define PROBLEM "https://judge.yosupo.jp/problem/counting_primes"

#include <algorithm>
#include <bitset>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <limits>
#include <vector>
using ll = long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../math/prime/counting_primes.cpp"

int main() {
    Scanner sc;
    Printer pr;
    long long n;
    sc.read(n);
    pr.puts(counting_primes(n));
    return 0;
}
