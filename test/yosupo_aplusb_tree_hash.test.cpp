#define STANDALONE

#include <algorithm>
#include <cassert>
#include <map>
#include <random>
#include <string>
#include <vector>
using namespace std;

using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../tree/structure/tree_hash.cpp"

string canonical_dfs(int v, const vector<vector<int>> &ch) {
    vector<string> subs;
    subs.reserve(ch[v].size());
    for (int to : ch[v]) subs.push_back(canonical_dfs(to, ch));
    sort(subs.begin(), subs.end());
    string res = "(";
    for (const auto &s : subs) res += s;
    res += ")";
    return res;
}

void self_check() {
    TreeHash empty(0);
    auto empty_ids = empty.build();
    assert(empty_ids.empty() && empty.kinds() == 0);
    auto [zero, no_ids] = TreeHash::classify({});
    assert(zero == 0 && no_ids.empty());
    assert(TreeHash::classify(0, {}) == TreeHash::classify({}));

    TreeHash singleton(1);
    auto ids = singleton.build();
    assert(ids.size() == 1 && ids[0] == singleton[0] && singleton.kinds() == 1);
    assert(TreeHash::classify(1, {}) == make_pair(1, ids));

    for (bool path : {false, true}) {
        int n = 200000;
        vector<pair<int, int>> edges;
        for (int v = 0; v < n - 1; ++v) edges.emplace_back(v, path ? v + 1 : n - 1);
        auto [count, direct] = TreeHash::classify(n, edges, n - 1);
        assert(count == (path ? n : 2));
        for (int v = 0; v < n; ++v) assert(direct[v] == (path ? v : int(v == n - 1)));
    }

    mt19937 rng(0);
    for (int tc = 0; tc < 300; ++tc) {
        int n = rng() % 30 + 1;
        int root = rng() % n;
        vector<pair<int, int>> edges;
        vector<int> perm(n);
        for (int v = 0; v < n; ++v) perm[v] = v;
        shuffle(perm.begin(), perm.end(), rng);
        vector<vector<int>> g(n);
        for (int v = 1; v < n; ++v) {
            int a = perm[rng() % v], b = perm[v];
            if (rng() & 1) swap(a, b);
            edges.emplace_back(a, b);
            g[a].push_back(b);
            g[b].push_back(a);
        }

        vector<int> parent(n, -1), order;
        order.reserve(n);
        vector<int> st(1, root);
        parent[root] = root;
        while (!st.empty()) {
            int v = st.back();
            st.pop_back();
            order.push_back(v);
            for (int to : g[v]) {
                if (to == parent[v]) continue;
                parent[to] = v;
                st.push_back(to);
            }
        }

        vector<vector<int>> ch(n);
        for (int v = 0; v < n; ++v) {
            if (v == root) continue;
            ch[parent[v]].push_back(v);
        }

        vector<string> canon(n);
        for (int i = n - 1; i >= 0; --i) canon[order[i]] = canonical_dfs(order[i], ch);

        shuffle(edges.begin(), edges.end(), rng);
        TreeHash th(n);
        for (auto [u, v] : edges) th.add_edge(u, v);
        auto id = th.build(root);
        assert(th.hash_id == id);
        assert(th.build(root) == id);
        auto [count, direct] = TreeHash::classify(parent);
        assert(direct == id && count == th.kinds());

        assert(TreeHash::classify(n, edges, root) == make_pair(count, id));

        map<string, int> expect;
        for (int v = 0; v < n; ++v) {
            if (!expect.count(canon[v])) expect[canon[v]] = expect.size();
        }
        assert(th.kinds() == (int)expect.size());
        auto default_ids = th.build();
        assert(TreeHash::classify(n, edges) == make_pair(th.kinds(), default_ids));
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                assert((id[i] == id[j]) == (canon[i] == canon[j]));
            }
        }
    }
}

int main() {
    self_check();
}
