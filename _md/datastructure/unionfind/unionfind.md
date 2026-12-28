---
title: UnionFind(素集合データ構造)
documentation_of: //datastructure/unionfind/unionfind.cpp
---

## 説明
頂点を互いに素な集合に分け、集合の併合と代表元の取得を扱う。

## できること
頂点数を $N$ とする。頂点番号は $0$ 以上 $N$ 未満とする。使用領域は $O(N)$。

- `UnionFind uf(n)` : `n` 頂点をそれぞれ独立した集合として作る。`n >= 0` が必要。$O(N)$
- `int root(int a)` : 頂点 `a` の代表元を返す。償却 $O(\alpha(N))$
- `MergeResult unite(int a, int b)` : `a` と `b` の集合を併合し、`{keep, absorbed}`（残る代表元と吸収される代表元）を返す。大きい集合の代表元を残し、同じ大きさなら `a` 側を残す。同じ集合なら `{root(a), -1}` を返す。併合したときだけ条件式で真になる。償却 $O(\alpha(N))$
- `int count() const` : 集合の数を返す。$O(1)$
- `int size(int i)` : `i` の属する集合の大きさを返す。償却 $O(\alpha(N))$
- `bool same(int a, int b)` : `a` と `b` が同じ集合に属するかどうかを返す。償却 $O(\alpha(N))$
- `vector<vector<int>> groups()` : 各集合の頂点列を返す。集合は代表元の昇順、各集合内は頂点番号の昇順に並ぶ。時間と返り値の領域は $O(N)$、作業領域は $O(1)$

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
`root` は親が代表元でなければ、親の親に直接つなぎ直して 2 段ずつ進む。
`groups` は代表元に記録した集合の大きさを一時的に出力先の添字に置き換える。全頂点を振り分けた後、各列の長さから集合の大きさを復元する。
