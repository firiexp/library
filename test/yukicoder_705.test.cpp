#define PROBLEM "https://yukicoder.me/problems/no/705"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../dp/larsch.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n;
    sc.read(n);
    vector<long long> a(n), x(n), y3(n), dp(n + 1);
    sc.read(a, x, y3);
    for (auto &y : y3) y = y * y * y;
    auto value = [&](int row, int col) {
        long long d = abs(a[row] - x[col]);
        return dp[col] + d * d * d + y3[col];
    };
    Larsch search(n, value);
    for (int row = 0; row < n; ++row) dp[row + 1] = value(row, search.next());
    pr.println(dp.back());
}
