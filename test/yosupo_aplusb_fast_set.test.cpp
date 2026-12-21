#define STANDALONE

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iterator>
#include <limits>
#include <random>
#include <set>
#include <utility>
#include <vector>
using namespace std;

#include "../datastructure/ordered_set/fast_set.cpp"

void self_check() {
    mt19937 rng(101);
    for (int n : {0, 1, 2, 63, 64, 65, 127, 128, 129, 4095, 4096, 4097, 262145}) {
        for (int mode = 0; mode < 3; ++mode) {
            vector<bool> present(n);
            set<int> expected;
            for (int i = 0; i < n; ++i) {
                present[i] = mode == 1 || (mode == 2 && rng() % 17 == 0);
                if (present[i]) expected.insert(i);
            }
            FastSet s(present), built(n);
            for (int x : expected) built.insert(x);
            assert(s.next(n) == -1 && s.prev(-1) == -1);
            for (int i = 0; i < n; ++i) assert(s.contains(i) == built.contains(i));
            for (int op = 0; op < 10000; ++op) {
                int x = rng() % (n + 1);
                auto next = expected.lower_bound(x);
                assert(s.next(x) == (next == expected.end() ? -1 : *next));
                int y = x - 1;
                auto prev = expected.upper_bound(y);
                assert(s.prev(y) == (prev == expected.begin() ? -1 : *--prev));
                if (x == n) continue;
                assert(s.contains(x) == bool(expected.count(x)));
                if (rng() & 1) {
                    s.insert(x);
                    s.insert(x);
                    expected.insert(x);
                } else {
                    s.erase(x);
                    s.erase(x);
                    expected.erase(x);
                }
            }
            for (int x : expected) s.erase(x);
            assert(s.next(0) == -1 && s.prev(n - 1) == -1);
        }
    }
}

void boundary_check() {
    struct Flag {
        bool value;
        explicit operator bool() const { return value; }
    };
    for (int n : {0, 1, 63, 64, 65, 4095, 4096, 4097, 262144, 262145}) {
        int count = 0;
        FastSet s(n, [&](unsigned i) {
            assert(i == unsigned(count));
            ++count;
            return Flag{i % 64 == 0};
        });
        assert(count == n);
        assert(s.next(n) == -1 && s.prev(-1) == -1);
        auto copy = s;
        for (int i = 0; i < n; ++i) {
            int next = (i + 63) / 64 * 64;
            assert(s.next(i) == (next < n ? next : -1));
            assert(s.prev(i) == i / 64 * 64);
            copy.erase(i);
            assert(copy.prev(i) == -1);
        }
        assert(copy.next(0) == -1);
        for (int i = n - 1; i >= 0; --i) {
            copy.insert(i);
            assert(copy.next(0) == i && copy.prev(n - 1) == n - 1);
        }
    }
}

int main() {
    self_check();
    boundary_check();
}
