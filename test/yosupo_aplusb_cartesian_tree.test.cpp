#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../tree/structure/cartesian_tree.cpp"

template<class T>
void check(const vector<T> &a) {
    auto tree = cartesian_tree(a);
    auto parents = cartesian_tree<false>(a);
    assert(parents.root == tree.root && parents.parent == tree.parent);
    assert(parents.left.empty() && parents.right.empty());
    assert(tree.parent.size() == a.size());
    assert(tree.left.size() == a.size());
    assert(tree.right.size() == a.size());

    int visited = 0;
    auto check_subtree = [&](auto &self, int l, int r, int v, int parent) -> void {
        if (l == r) {
            assert(v == -1);
            return;
        }
        int first_min = min_element(a.begin() + l, a.begin() + r) - a.begin();
        assert(v == first_min && tree.parent[v] == parent);
        self(self, l, v, tree.left[v], v);
        assert(v == visited);
        ++visited;
        self(self, v + 1, r, tree.right[v], v);
    };
    check_subtree(check_subtree, 0, a.size(), tree.root, -1);
    assert(visited == (int)a.size());
}

struct Key {
    long long value;
    explicit Key(long long value) : value(value) {}
    Key(const Key &) = delete;
    Key(Key &&) = default;
    bool operator<(const Key &other) const { return value < other.value; }
};

template<class T>
void boundaries() {
    T low = numeric_limits<T>::min(), high = numeric_limits<T>::max();
    check(vector<T>{high, low, high, T(0), low, low});
}

int main() {
    boundaries<signed char>();
    boundaries<unsigned char>();
    boundaries<short>();
    boundaries<unsigned short>();
    boundaries<int>();
    boundaries<unsigned>();
    boundaries<long>();
    boundaries<unsigned long>();
    boundaries<long long>();
    boundaries<unsigned long long>();
    vector<Key> keys;
    for (long long x : {LLONG_MAX, 0LL, LLONG_MIN, LLONG_MAX, LLONG_MIN}) keys.emplace_back(x);
    check(keys);
    for (int n = 0, count = 1; n <= 8; ++n, count *= 3) {
        for (int mask = 0; mask < count; ++mask) {
            int code = mask;
            vector<int> a(n);
            for (int &x : a) {
                x = code % 3 - 1;
                code /= 3;
            }
            check(a);
        }
    }
    vector<int> a(100);
    iota(a.begin(), a.end(), 0);
    check(a);
    reverse(a.begin(), a.end());
    check(a);
    a.assign(200000, 1);
    auto parents = cartesian_tree<false>(a);
    assert(parents.root == 0);
    for (int i = 0; i < (int)a.size(); ++i) assert(parents.parent[i] == i - 1);
    a.back() = 0;
    parents = cartesian_tree<false>(a);
    assert(parents.root == (int)a.size() - 1 && parents.parent.back() == -1);
    assert(parents.parent[0] == parents.root);
    for (int i = 1; i < parents.root; ++i) assert(parents.parent[i] == i - 1);
}
