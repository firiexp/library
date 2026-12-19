#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
constexpr int MOD = 1000000007;

#include "../util/basic/fastio.cpp"
#include "../fps/core/fft.cpp"
#include "../fps/recurrence/fastkitamasa.cpp"
namespace fastkitamasa_test {
using poly = ArbitraryModPoly;
using mint = ArbitraryModPoly::mint;
}
#include "fastkitamasa_self_check.cpp"

int main() {
    fastkitamasa_test::self_check();
}
