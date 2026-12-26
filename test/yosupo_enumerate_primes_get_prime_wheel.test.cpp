#define PROBLEM "https://judge.yosupo.jp/problem/enumerate_primes"

#include <algorithm>
#include <cassert>
#include <iterator>
#include <limits>
#include <cmath>
#include <vector>
#include <array>
using namespace std;
using ll = long long;
using ull = unsigned long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../math/prime/get_prime_wheel.cpp"

int main() {
    Scanner sc;
    Printer pr;

    int n, a, b;
    sc.read(n, a, b);

    PrimeWheelSieve prime(n, a, b);

    pr.puts(prime.count, prime.picked.size());

    pr.puts(prime.picked);
}
