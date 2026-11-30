---
title: 木ハッシュ(Tree Hash)
documentation_of: //tree/structure/tree_hash.cpp
---

## 説明
根付き木の各頂点に、部分木の同型類を表す id を割り当てる。

## できること
頂点数を $N$ とする。

- `TreeHash th(n)`
  `n` 頂点の木を作る。$O(N)$
- `void add_edge(int u, int v)`
  無向辺を追加する。償却 $O(1)$
- `vector<int> build(int root = 0)`
  `root` を根として部分木 id を構築して返す。$O(N)$
- `int th[v]`
  頂点 `v` の部分木 id を返す。$O(1)$
- `int kinds()`
  異なる同型類の個数を返す。$O(1)$

## 使い方
辺をすべて追加してから `build(root)` を呼ぶ。
返る id は同じ `build` の中でのみ意味を持ち、`id[v] == id[u]` のときに限って
`v` と `u` の部分木は同型である。
別々の木の比較や頂点対応の復元には `tree/structure/tree_isomorphism.cpp` の `tree_isomorphism` / `rooted_tree_isomorphism` を使う。

```cpp
TreeHash th(n);
for (auto [u, v] : edges) th.add_edge(u, v);
auto id = th.build(0);
```

## 実装上の補足
葉を同じ同型類とし、部分木の高さが低い順に、子の同型類とその個数で親を分類する。
