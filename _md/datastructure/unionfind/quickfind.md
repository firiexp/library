---
title: Quick Find（頂点一覧を持つ素集合）
documentation_of: //datastructure/unionfind/quickfind.cpp
---

## 説明
集合に属する頂点を列挙できる素集合データ構造。

## できること
頂点数を $N$ とする。

- `QuickFind(int n)`
  `0..n-1` をそれぞれ別集合として初期化する。$O(N)$
- `int root(int a) const`
  `a` が属する集合の代表元を返す。$O(1)$
- `bool same(int a, int b) const`
  `a` と `b` が同じ集合なら `true` を返す。$O(1)$
- `MergeResult unite(int a, int b)`
  `a` と `b` の集合を併合し、`MergeResult{keep, absorbed}`（残る代表元と吸収される代表元）を返す。同じ集合なら `{root(a), -1}`。条件式では併合したときだけ真になる。最悪 $O(N)$、成功した併合全体で $O(N \log N)$
- `MergeResult unite(int a, int b, F&& on_merge)`
  `a` と `b` の集合を併合する。異なる集合なら併合直前に `on_merge(keep, absorbed)` を1回呼ぶ。コールバックの処理時間を除き、最悪 $O(N)$、成功した併合全体で $O(N \log N)$
- `int count() const`
  集合の数を返す。$O(1)$
- `int size(int a) const`
  `a` が属する集合のサイズを返す。$O(1)$
- `ComponentRange components(int x) const`
  `x` が属する集合の頂点一覧を参照する `ComponentRange` を返す。`begin()`、`end()`、`size()`、`operator[]` を使える。併合後は取得し直す。$O(1)$

## 使い方
`on_merge(keep, absorbed)` の中では併合前の集合を参照できる。
`components(absorbed)` で吸収される側の頂点だけを列挙すると、各頂点を訪れる回数は全体で $O(\log N)$ に収まる。
コールバック内では同じ `QuickFind` の `unite` を呼ばない。

```cpp
QuickFind uf(3);
vector<int> sum = {2, 3, 5};
auto merge = [&](int keep, int absorbed) {
    sum[keep] += sum[absorbed];
};
auto r = uf.unite(0, 1, merge);  // 真, r.keep == 0, r.absorbed == 1
auto same = uf.unite(1, 0);      // 偽, same.keep == 0, same.absorbed == -1
uf.unite(2, 1, merge);
int total = sum[uf.root(2)];     // 10
auto group = uf.components(2);
vector<int> members(group.begin(), group.end());
```
