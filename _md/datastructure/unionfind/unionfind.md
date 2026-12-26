---
title: UnionFind(素集合データ構造)
documentation_of: //datastructure/unionfind/unionfind.cpp
---

## 説明
頂点を互いに素な集合に分け、集合の併合と代表元の取得を扱う。

## できること
頂点数を $N$ とする。

- `UnionFind uf(n)` : `n` 頂点をそれぞれ独立した集合として作る。$O(N)$
- `int root(int a)` : 頂点 `a` の代表元を返す。償却 $O(\alpha(N))$
- `MergeResult unite(int a, int b)` : 頂点 `a` と `b` の集合を併合し、`MergeResult{keep, absorbed}`（残る代表元と吸収される代表元）を返す。同じ集合なら `{root(a), -1}`。条件式では併合したときだけ真になる。償却 $O(\alpha(N))$
- `int count() const` : 集合の数を返す。$O(1)$
- `int size(int i)` : `i` の属する集合の大きさを返す。償却 $O(\alpha(N))$
- `bool same(int a, int b)` : `a` と `b` が同じ集合に属するかどうかを返す。償却 $O(\alpha(N))$
- `vector<vector<int>> groups()` : 各集合の頂点列を返す。集合は代表元の昇順、各集合内は頂点番号の昇順に並ぶ。時間・領域 $O(N)$

## 使い方
`UnionFind uf(n);` を作り、`unite(a, b)` で併合し、`same(a, b)` で連結性を判定する。

```cpp
vector<long long> sum{3, 5, 7};
UnionFind uf(3);
if (auto r = uf.unite(0, 1)) {      // r.keep == 0, r.absorbed == 1
    sum[r.keep] += sum[r.absorbed];
}
auto same = uf.unite(1, 0);         // !same, same.keep == 0, same.absorbed == -1
long long value = sum[uf.root(1)];  // 8
```

他の UnionFind や木クエリとの使い分けは[木のパス・LCA・UnionFind の選び方](../../guides/tree_and_unionfind_guide.html)を参照。

## 実装上の補足
大きい集合の代表元を残し、同じ大きさなら第1引数側を残す。
