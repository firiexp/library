#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../math/gf2/xor_basis.cpp"

template<class T>
inline void check_reduced(const XorBasis<T>& a) {
    using U = typename XorBasis<T>::U;
    U mask = 0;
    int rank = 0;
    for (int i = 0; i < XorBasis<T>::B; ++i) {
        U x = a.basis[i];
        if (!x) continue;
        U bit = U(1) << i;
        assert((x >> i) == 1 && (x & a.pivots) == bit);
        mask |= bit;
        ++rank;
    }
    assert(mask == a.pivots && rank == a.size());
}

inline void exhaustive_check() {
    vector<uint32_t> spaces{1};
    set<uint32_t> seen{1};
    for (int i = 0; i < (int)spaces.size(); ++i) {
        uint32_t mask = spaces[i];
        for (int x = 1; x < 32; ++x) {
            if ((mask >> x) & 1) continue;
            uint32_t next = mask;
            for (int y = 0; y < 32; ++y) {
                if ((mask >> y) & 1) next |= uint32_t(1) << (x ^ y);
            }
            if (seen.insert(next).second) spaces.push_back(next);
        }
    }
    assert(spaces.size() == 374);
    vector<XorBasis<unsigned>> bases(spaces.size());
    for (int i = 0; i < (int)spaces.size(); ++i) {
        for (int x = 0; x < 32; ++x) {
            if ((spaces[i] >> x) & 1) bases[i].add(x);
        }
    }
    const auto original = bases;
    for (int i = 0; i < (int)spaces.size(); ++i) {
        for (int j = 0; j < (int)spaces.size(); ++j) {
            auto common = bases[i].intersection(bases[j]);
            uint32_t mask = spaces[i] & spaces[j];
            check_reduced(common);
            int count = 0;
            unsigned largest = 0;
            for (unsigned x = 0; x < 32; ++x) {
                bool member = (mask >> x) & 1;
                assert(common.contains(x) == member);
                if (member) {
                    largest = x;
                    ++count;
                }
            }
            assert((1 << common.size()) == count);
            assert(common.get_min() == 0);
            assert(common.get_max() == largest);
            auto merged = common;
            merged.merge(bases[i]);
            assert(merged.size() == bases[i].size());
        }
        assert(bases[i].basis == original[i].basis && bases[i].size() == original[i].size());
    }
}

template<class T>
inline void wide_check() {
    mt19937_64 rng(131);
    for (int rep = 0; rep < 3000; ++rep) {
        XorBasis<T> a, b, empty;
        int n = rng() % 65, m = rng() % 65;
        for (int i = 0; i < n; ++i) a.add(static_cast<T>(rng()));
        for (int i = 0; i < m; ++i) b.add(static_cast<T>(rng()));
        a.add(0);
        b.add(0);
        auto common = a.intersection(b), reversed = b.intersection(a);
        auto merged = a;
        merged.merge(b);
        assert(common.size() == a.size() + b.size() - merged.size());
        check_reduced(a);
        check_reduced(b);
        check_reduced(common);
        check_reduced(merged);
        assert(common.size() == reversed.size() && common.basis == reversed.basis);
        for (auto x : common.basis) {
            assert(a.contains(static_cast<T>(x)) && b.contains(static_cast<T>(x)));
            assert(reversed.contains(static_cast<T>(x)));
        }
        auto self = a.intersection(a);
        assert(self.size() == a.size());
        for (auto x : a.basis) assert(self.contains(static_cast<T>(x)));
        assert(a.intersection(empty).empty() && empty.intersection(a).empty());
    }
    XorBasis<T> full, high;
    for (int i = 0; i < 64; ++i) {
        bool added = full.add(static_cast<T>(1ULL << i));
        assert(added);
    }
    high.add(static_cast<T>(1ULL << 63));
    auto common = full.intersection(high);
    assert(common.size() == 1 && common.contains(static_cast<T>(1ULL << 63)));
    assert(full.intersection(full).size() == 64);
    bool duplicate = high.add(static_cast<T>(1ULL << 63));
    assert(!duplicate);
}

#if defined(__SIZEOF_INT128__)
inline void check_128() {
    using U = __uint128_t;
    XorBasis<U> a, b;
    U high = U(1) << 127, mid = U(1) << 64;
    a.add(high | 1);
    a.add(mid | 3);
    b.add(high | mid | 2);
    b.add(4);
    auto common = a.intersection(b);
    check_reduced(common);
    assert(common.size() == 1 && common.get_max() == (high | mid | 2));
    mt19937_64 rng(951);
    for (int i = 0; i < 126; ++i) {
        a.add(U(rng()) << 64 | rng());
        b.add(U(rng()) << 64 | rng());
        auto joined = a;
        joined.merge(b);
        auto c = b.intersection(a);
        check_reduced(c);
        assert(c.size() == a.size() + b.size() - joined.size());
        for (auto x : c.basis) assert(a.contains(x) && b.contains(x));
    }
}
#endif

int main() {
#if defined(__SIZEOF_INT128__)
    check_128();
#endif
    exhaustive_check();
    wide_check<unsigned long long>();
    wide_check<long long>();
}
