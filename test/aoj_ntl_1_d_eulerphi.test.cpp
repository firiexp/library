#define PROBLEM "http://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=NTL_1_D"

#include <algorithm>
#include <cassert>
#include <climits>
#include <vector>
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../math/multiplicative/eulerphi.cpp"

int main() {
    Scanner sc;
    Printer pr;

    long long n;
    sc.read(n);
    pr.println(eulerphi(n));
    return 0;
}
