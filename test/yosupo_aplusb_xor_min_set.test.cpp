#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/ordered_set/xor_min_set.cpp"

int main() {
    XorMinSet tr;
    assert(tr.xor_min(0) == -1);
    for (int mask = 1; mask < (1 << 16); ++mask) {
        for (int d = 0; d < 16; ++d) {
            if ((mask >> d) & 1) tr.insert(d);
            else tr.erase(d);
        }
        for (int x = 0; x < 16; ++x) {
            int y = 0;
            while (!(mask & (1 << (x ^ y)))) ++y;
            assert(tr.xor_min(x) == y);
        }
    }

    mt19937 rng(456);
    vector<int> a{0, 1, 15, 16, INT_MAX - 1, INT_MAX};
    for (int i = 0; i <= 30; ++i) {
        a.push_back(1 << i);
        a.push_back(INT_MAX ^ (1 << i));
    }
    for (int i = 0; i < 1000; ++i) a.push_back(rng() & INT_MAX);
    for (int mask : {0, 255, 65535, INT_MAX}) {
        XorMinSet s;
        if (mask == 65535) s.reserve(a.size());
        set<int> ref;
        for (int it = 0; it < 20000; ++it) {
            int x = a[rng() % a.size()] & mask;
            if (rng() % 2) {
                bool got = s.insert(x);
                bool want = ref.insert(x).second;
                assert(got == want);
            } else {
                bool got = s.erase(x);
                bool want = ref.erase(x);
                assert(got == want);
            }
            assert(s.size() == (int)ref.size());
            assert(s.contains(x) == bool(ref.count(x)));
            int q = rng() & INT_MAX, ans = -1;
            for (int y : ref) {
                if (ans < 0 || (q ^ y) < ans) ans = q ^ y;
            }
            assert(s.xor_min(q) == ans);
            assert(s.contains(q) == bool(ref.count(q)));
        }
        for (int y : ref) s.erase(y);
        assert(!s.size());
        assert(s.xor_min(INT_MAX) == -1);
    }

    XorMinSet s;
    for (int j = 0; j < 4; ++j) {
        for (int i = 0; i < 100000; ++i) s.insert(i << 14);
        for (int i = 0; i < 100000; ++i) {
            assert(s.xor_min((i << 14) + j) == j);
            s.erase(i << 14);
        }
        assert(s.size() == 0);
    }
}
