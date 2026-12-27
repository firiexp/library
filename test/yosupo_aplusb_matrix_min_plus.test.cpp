#define STANDALONE

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <utility>
#include <vector>
using namespace std;

namespace nested_matrix {
#include "../math/linear_algebra/matrix.cpp"
}

struct MinPlus {
    using T = long long;
    static T zero() { return 1LL << 60; }
    static T one() { return 0; }
    static T mul(T a, T b) { return a == zero() || b == zero() ? zero() : a + b; }
    static void add(T &a, T b) { a = min(a, b); }
};

int main() {
    assert(nested_matrix::Matrix<nested_matrix::SemiRing<int>>::I(1)[0][0] == 1);
    nested_matrix::Matrix<MinPlus> a(2);
    a[0][1] = 2;
    a[1][0] = 3;
    const auto inf = MinPlus::zero();
    const vector<vector<long long>> square = {{5, inf}, {inf, 5}};
    assert((a * a).to_vector() == square);
    assert(a.pow(2).to_vector() == square);
    assert((a.pow_apply(2, {1, 4}) == vector<long long>{6, 9}));
    auto [power, sum] = a.pow_sum(2);
    assert(power.to_vector() == square);
    assert((sum.to_vector() == vector<vector<long long>>{{0, 2}, {3, 0}}));
}
