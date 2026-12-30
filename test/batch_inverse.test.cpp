#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../math/modular/batch_inverse.cpp"
#include "../math/modular/modint_arbitrary.cpp"
inline constexpr int MOD = 17;
#include "../math/modular/modint.cpp"

template<class Mint>
inline void check(const vector<Mint>& a) {
    auto original = a;
    auto result = batch_inverse(a);
    assert(a == original && result.size() == a.size());
    for (size_t i = 0; i < a.size(); ++i) {
        assert(result[i] == a[i].inv());
        assert(a[i] * result[i] == Mint(1));
    }
}

template<unsigned Mod>
inline void check_mod() {
    using Mint = modint<Mod>;
    check(vector<Mint>{});
    check(vector<Mint>{1});
    check(vector<Mint>{Mod - 1});
    check(vector<Mint>(1000, Mod - 1));
    vector<Mint> all;
    for (unsigned i = 1; i < min(Mod, 100U); ++i) all.push_back(i);
    check(all);
    mt19937 rng(Mod);
    for (int trial = 0; trial < 300; ++trial) {
        vector<Mint> a(rng() % 101);
        for (auto& x : a) x = 1 + rng() % (Mod - 1);
        check(a);
    }
}

struct Counted {
    inline static int multiplies = 0, inversions = 0;
    int x;
    Counted(int x = 0) : x(x) {}
    void operator*=(const Counted& b) {
        ++multiplies;
        x = x * b.x % 35;
    }
    Counted inv() const {
        ++inversions;
        for (int i = 1; i < 35; ++i) if (x * i % 35 == 1) return i;
        assert(false);
        return 0;
    }
};

inline void counts(int n) {
    vector<Counted> a(n);
    int x = 1;
    for (auto &v : a) {
        while (gcd(x, 35) != 1) ++x;
        v = x++ % 35;
    }
    Counted::inversions = Counted::multiplies = 0;
    auto b = batch_inverse(a);
    assert(a.size() == b.size());
    for (int i = 0; i < n; ++i) assert(a[i].x * b[i].x % 35 == 1);
    assert(Counted::inversions == int(n > 0));
    assert(Counted::multiplies == 3 * max(0, n - 1));
}

int main() {
    for (int i = 0; i <= 129; ++i) counts(i);
    for (int i = 65529; i <= 65544; ++i) counts(i);
    vector<modint<4294967295U>> a;
    for (uint i = 1; i <= 10000; ++i) if (gcd(i, 4294967295U) == 1) a.push_back(4294967295U - i);
    check(a);
    dynamic_mint::set_mod(12);
    check(vector<dynamic_mint>{1, 5, 7, 11});
    check(vector<mint>{2, 3, 4});
    dynamic_modint<1>::set_mod(1);
    check(vector<dynamic_modint<1>>{0});
    check(vector<modint<1>>{0});
    check_mod<2>();
    check_mod<3>();
    check_mod<17>();
    check_mod<998244353>();
    check_mod<1000000007>();
}
