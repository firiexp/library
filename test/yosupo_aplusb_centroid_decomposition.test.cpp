#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../tree/centroid/centroid_decomposition.cpp"
#include "../tree/centroid/centroid_decomposition_query_helper.cpp"

void check(const CentroidDecomposition &cd, int c, int p, vector<bool> component) {
    assert(component[c] && cd.parent[c] == p);
    int n = count(component.begin(), component.end(), true);
    component[c] = false;
    for (int child : cd.children[c]) {
        assert(component[child]);
        vector<bool> part(cd.n);
        vector<int> queue{child};
        part[child] = true;
        for (int i = 0; i < (int)queue.size(); ++i) {
            for (int u : cd.G[queue[i]]) {
                if (component[u] && !part[u]) {
                    part[u] = true;
                    queue.push_back(u);
                }
            }
        }
        assert(2 * (int)queue.size() <= n);
        for (int u : queue) component[u] = false;
        check(cd, child, c, part);
    }
    assert(count(component.begin(), component.end(), true) == 0);
}

int main() {
    CentroidDecomposition empty(0);
    int root = empty.build();
    assert(root == -1 && empty.root == -1 && empty.children.empty() && empty.parent.empty());

    mt19937 rng(736);
    for (int n = 1; n <= 50; ++n) {
        for (int trial = 0; trial < 20; ++trial) {
            CentroidDecomposition cd(n);
            for (int i = 1; i < n; ++i) cd.add_edge(i, trial ? rng() % i : 0);
            for (int start : {0, n - 1, int(rng() % n)}) {
                root = cd.build(start);
                assert(root == cd.root);
                check(cd, root, -1, vector<bool>(n, true));
                CentroidDecompositionQueryHelper helper(n);
                int other = helper.build_from(cd.G, start);
                assert(other == root && helper.parent == cd.parent && helper.tree == cd.children);
            }
        }
    }
    CentroidDecomposition forest(4);
    forest.add_edge(0, 1);
    forest.add_edge(2, 3);
    root = forest.build();
    assert(root == 0 && forest.parent[1] == 0);
    root = forest.build(3);
    assert(root == 3 && forest.parent[2] == 3 && forest.children[0].empty() && forest.parent[1] == -1);

    int n = 200000;
    CentroidDecomposition path(n);
    for (int i = 1; i < n; ++i) path.add_edge(i - 1, i);
    root = path.build();
    assert(root == n / 2 - 1);
    root = path.build(n - 1);
    assert(root == n / 2);
    for (int v = 0; v < n; ++v) {
        int depth = 0;
        for (int u = v; u != -1; u = path.parent[u]) {
            ++depth;
            assert(depth <= 18);
        }
    }
}
