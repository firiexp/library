#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=2907"

#include <array>
#include <cassert>
#include <limits>
#include <algorithm>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
using namespace std;

#include <cstdio>
#include <cstring>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../string/trie/radix_trie.cpp"
#include "../datastructure/segmenttree/binaryindexedtree.cpp"

int main() {
    Scanner sc;
    Printer pr;

    int n, q;
    sc.read(n, q);
    vector<string> words(n);
    for (auto& word : words) sc.read(word);
    RadixTrie<> pref(words);
    for (auto& word : words) reverse(word.begin(), word.end());
    RadixTrie<> suff(words);
    vector<int> suff_pos(n);
    for (int i = 0; i < n; ++i) suff_pos[suff.order[i]] = i;

    struct Event { int l, r, id, sign, next; };
    vector<int> head(n + 1, -1), ans(q);
    vector<Event> events;
    events.reserve(size_t(q) * 2);
    auto add = [&](int x, int l, int r, int id, int sign) {
        events.push_back({l, r, id, sign, head[x]});
        head[x] = int(events.size()) - 1;
    };
    string p, s;
    for (int i = 0; i < q; ++i) {
        sc.read(p, s);
        auto [lp, rp] = pref.range(p);
        if (lp == rp) continue;
        reverse(s.begin(), s.end());
        auto [ls, rs] = suff.range(s);
        if (ls == rs) continue;
        add(rp, ls, rs, i, 1);
        add(lp, ls, rs, i, -1);
    }

    BIT<int> bit(n);
    for (int i = 0; i <= n; ++i) {
        if (i) bit.add(suff_pos[pref.order[i - 1]], 1);
        for (int j = head[i]; j != -1; j = events[j].next) {
            const auto& e = events[j];
            ans[e.id] += e.sign * bit.sum(e.l, e.r);
        }
    }
    for (int x : ans) pr.puts(x);
}
