#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../string/palindrome/palindromic_tree_deque.cpp"

struct Oracle {
    PalindromicTreeDeque tree;
    string s;

    void check() const {
        set<string> palindromes;
        int prefix = 0, suffix = 0;
        for (int l = 0; l < (int)s.size(); ++l) {
            for (int r = l + 1; r <= (int)s.size(); ++r) {
                string part = s.substr(l, r - l);
                if (!equal(part.begin(), part.end(), part.rbegin())) continue;
                palindromes.insert(part);
                if (l == 0) prefix = max(prefix, r - l);
                if (r == (int)s.size()) suffix = max(suffix, r - l);
            }
        }
        assert(tree.distinct_count() == (int)palindromes.size());
        assert(tree.longest_prefix() == prefix);
        assert(tree.longest_suffix() == suffix);
    }

    void push(bool front, char c) {
        if (front) {
            s.insert(s.begin(), c);
            tree.push_front(c);
        } else {
            s.push_back(c);
            tree.push_back(c);
        }
        check();
    }

    char pop(bool front) {
        char c;
        if (front) {
            c = s.front();
            s.erase(s.begin());
            tree.pop_front();
        } else {
            c = s.back();
            s.pop_back();
            tree.pop_back();
        }
        check();
        return c;
    }
};

inline void enumerate(Oracle &o, int depth) {
    if (depth == 0) return;
    for (bool front : {false, true}) {
        for (char c : {'a', 'b'}) {
            o.push(front, c);
            enumerate(o, depth - 1);
            o.pop(front);
        }
        if (!o.s.empty()) {
            char c = o.pop(front);
            enumerate(o, depth - 1);
            o.push(front, c);
        }
    }
}

inline void all_bytes() {
    PalindromicTreeDeque tree;
    for (int step : {1, 17, 255}) {
        for (int i = 0; i < 256; ++i) {
            tree.push_front(char(i * step % 256));
            assert(tree.distinct_count() == i + 1);
        }
        for (int i = 0; i < 1024; ++i) {
            tree.pop_back();
            assert(tree.distinct_count() == 255);
            tree.push_front(char(i * step % 256));
            assert(tree.distinct_count() == 256);
            assert(tree.longest_prefix() == 1);
            assert(tree.longest_suffix() == 1);
        }
        for (int i = 255; i >= 0; --i) {
            tree.pop_front();
            assert(tree.distinct_count() == i);
        }
        assert(tree.longest_prefix() == 0 && tree.longest_suffix() == 0);
    }
}

inline void nested(bool front) {
    PalindromicTreeDeque tree;
    auto push = [&](char c) {
        if (front) tree.push_front(c);
        else tree.push_back(c);
    };
    auto pop = [&]() {
        if (front) tree.pop_front();
        else tree.pop_back();
    };
    auto check = [&](int count, int last, int first) {
        assert(tree.distinct_count() == count);
        assert(tree.longest_prefix() == (front ? last : first));
        assert(tree.longest_suffix() == (front ? first : last));
    };
    constexpr int n = (1 << 16) - 1;
    for (int round = 0; round < 2; ++round) {
        for (int i = 1, p = 1; i <= n; ++i) {
            int j = 0;
            for (int x = i; x % 2 == 0; x /= 2) ++j;
            push(char(17 * j));
            if (i == 2 * p) p *= 2;
            check(i, 2 * (i - p) + 1, i == 2 * p - 1 ? i : p - 1);
        }
        for (int j = 0; j < 16; ++j) {
            push(char(17 * j));
            check(n + 1, (1 << j) + 1, n);
            pop();
        }
        auto copy = tree;
        for (int i = n, p = (n + 1) / 2; i > 0; --i) {
            if (i < p) p /= 2;
            check(i, 2 * (i - p) + 1, i == 2 * p - 1 ? i : p - 1);
            pop();
        }
        check(0, 0, 0);
        assert(copy.distinct_count() == n && copy.longest_prefix() == n && copy.longest_suffix() == n);
    }
}

int main() {
    all_bytes();
    nested(false);
    nested(true);
    Oracle o;
    o.check();
    enumerate(o, 7);
    for (bool front : {false, true}) {
        for (char c : string("abaaba")) o.push(front, c);
        o.pop(!front);
        o.pop(front);
        o.push(front, 'a');
        o.push(!front, 'a');
        while (!o.s.empty()) o.pop(front);
        for (int step : {1, 16}) {
            for (int i = 0; i < 16; ++i) {
                o.push(front, char(i * step));
                o.push(front, char(255));
                o.push(front, char(i * step));
            }
            Oracle copy = o;
            while (!o.s.empty()) {
                o.pop(front);
                copy.pop(!front);
            }
        }
    }

    mt19937 rng(543);
    for (int round = 0; round < 64; ++round) {
        for (int step = 0; step < 180; ++step) {
            bool front = rng() % 2;
            if (o.s.empty() || (o.s.size() < 24 && rng() % 2)) {
                static constexpr unsigned char alphabet[] = {0, 1, 15, 16, 128, 255};
                o.push(front, (char)alphabet[rng() % 6]);
            } else {
                o.pop(front);
            }
        }
        while (!o.s.empty()) o.pop(rng() % 2);
    }
}
