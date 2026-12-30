---
title: 動的な木の部分木加算・部分木和(Euler Tour Tree)
documentation_of: //tree/dynamic_tree/euler_tour_tree.cpp
---

## 説明
森の辺を追加・削除しながら、部分木の各頂点に同じ値を足したり、部分木の頂点数と頂点値の和を求めたりする。
部分木は辺 `(v, p)` の `p` を親としたときの `v` 側とする。

## できること
頂点数 $N$ は $3N-2$ が `int` に収まる範囲とする。
`cut` と親を指定した部分木操作の計算量は、辺のハッシュ値が一様に分布するときの期待値である。

- `EulerTourTree tree(values)`
  `vector<long long>` の初期頂点値から、辺のない森を作る。$O(N)$
- `bool link(u, v)`
  異なる連結成分の頂点 `u, v` を辺で結んで `true` を返す。同じ連結成分なら追加せず `false` を返す。償却 $O(\log N)$
- `bool cut(u, v)`
  辺 `(u, v)` を削除して `true` を返す。辺がなければ `false` を返す。償却 $O(\log N)$
- `void subtree_add(v, p, x)`
  `p` を親とした `v` の部分木の各頂点に `x` を足す。償却 $O(\log N)$
- `long long subtree_sum(v, p)`
  `p` を親とした `v` の部分木の頂点値の和を返す。償却 $O(\log N)$
- `SubtreeInfo subtree_info(v, p)`
  同じ部分木の頂点数 `int size` と頂点値の和 `long long sum` をまとめて返す。償却 $O(\log N)$
- `void vertex_add(v, x)`
  頂点 `v` に `x` を足す。$O(\log N)$
- `long long get(v) const`
  頂点 `v` の値を返す。$O(\log N)$
- `bool connected(u, v)`
  頂点 `u, v` が同じ連結成分かを返す。償却 $O(\log N)$

## 使い方
頂点番号は `0..values.size()-1` とする。初期の辺も `link` で追加する。
`subtree_add`・`subtree_sum`・`subtree_info` の親 `p` は、現在 `v` と辺でつながっている頂点を指定する。
`p=-1` を指定すると `v` の連結成分全体を扱い、孤立点にも使える。
初期値と加算量には負の値も使える。取得する頂点値や和は `long long` に収まるものとする。

```cpp
EulerTourTree tree(values);
for (auto [u, v] : edges) tree.link(u, v);
tree.subtree_add(v, p, x);
auto sum = tree.subtree_sum(v, p);
auto info = tree.subtree_info(v, p);
auto component = tree.subtree_info(v, -1);
tree.cut(u, v);
tree.link(w, z);
```

## 実装上の補足
初期の辺は循環リストにまとめて追加し、最初の削除または部分木操作の時点で葉パック付きの AVL 木へ移行する。
各頂点と往復の辺を巡回列に記録して区間和で部分木を集計し、和と遅延加算は符号なし整数で保持する。
削除した辺やノードを再利用するため、使用領域は操作数によらず $O(N)$。
