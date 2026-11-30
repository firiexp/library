#define PROBLEM "https://judge.yosupo.jp/problem/palindromes_in_deque"

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../string/palindrome/palindromic_tree_deque.cpp"

int main() {
    Scanner sc;
    Printer pr;
    PalindromicTreeDeque tree;
    int q;
    sc.read(q);
    while (q--) {
        int t;
        sc.read(t);
        if (t < 2) {
            char c;
            sc.read(c);
            if (t == 0) tree.push_front(c);
            else tree.push_back(c);
        } else if (t == 2) {
            tree.pop_front();
        } else {
            tree.pop_back();
        }
        pr.println(tree.distinct_count(), tree.longest_prefix(), tree.longest_suffix());
    }
}
