#define STANDALONE

#include "../fps/recurrence/fastkitamasa.cpp"
#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../util/basic/fastio.cpp"
#include "../fps/core/ntt.cpp"
#include "../fps/recurrence/fastkitamasa.cpp"
#include "fastkitamasa_self_check.cpp"

int main() {
    fastkitamasa_test::self_check();
}
