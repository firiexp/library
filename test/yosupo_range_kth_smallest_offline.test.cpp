#define PROBLEM "https://judge.yosupo.jp/problem/range_kth_smallest"

#include <algorithm>
#include <array>
#include <cassert>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;

#include "../datastructure/range_statistics/offline_range_kth_smallest.cpp"
#include "../util/basic/fastio.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, q;
    in.read(n);
    in.read(q);
    vector<int> a(n);
    for (int& x : a) in.read(x);

    auto read = [&]() {
        int l, r, k;
        in.read(l);
        in.read(r);
        in.read(k);
        return array<int, 3>{l, r, k};
    };
    offline_range_kth_smallest(a, q, read, [&](int x) { out.puts(x); });
}
