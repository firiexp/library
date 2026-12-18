#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/0334"

#include <algorithm>
#include <queue>
#include <vector>
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../graph/matching/bipartite_matching_lexmin.cpp"

int main() {
    Scanner sc;
    Printer pr;

    int n;
    sc.read(n);
    n--;
    BipartiteMatchingLexMin G(n, n);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            int x;
            sc.read(x);
            if (x) {
                G.add_edge(j, i);
            }
        }
    }
    auto matching = G.max_matching();
    if (matching != n) {
        pr.puts("no");
        return 0;
    }
    pr.puts("yes");
    for (int i = 0; i < n; ++i) {
        pr.puts(G.match_left[i] + 1);
    }
    return 0;
}
