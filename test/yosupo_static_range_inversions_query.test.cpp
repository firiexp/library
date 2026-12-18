#define PROBLEM "https://judge.yosupo.jp/problem/static_range_inversions_query"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <vector>
#include <numeric>
#include <utility>

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../datastructure/range_statistics/static_range_inversions.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, q;
    sc.read(n, q);
    vector<int> a(n);
    for (int i = 0; i < n; ++i) sc.read(a[i]);
    vector<pair<int, int>> ranges(q);
    for (auto& [l, r] : ranges) sc.read(l, r);
    for (auto x : static_range_inversions(a, ranges)) pr.puts(x);
}
