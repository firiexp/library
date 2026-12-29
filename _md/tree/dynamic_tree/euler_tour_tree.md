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
初期の辺は Union-Find で連結性を調べながら、オイラーツアーを表す循環リストに追加する。
辺を初めて削除するときか、最初の部分木操作で、追加済みの辺数に比例する時間をかけて巡回列を AVL 木に移す。
その後は直近の `link` による列の結合を必要になるまで遅らせる。

巡回列には各頂点を1回、各辺を往復で2回記録し、連続する要素を葉にまとめる。
部分木の集計では巡回列の先頭から辺 `(v, p)` を通る位置までの頂点数と和を、往路と復路でそれぞれ求める。
`v` から `p` に向かう位置での集計値から、`p` から `v` に向かう位置での集計値を引く。
対象の区間が列の末尾から先頭にまたがる場合は連結成分全体の頂点数と和を足す。

和と遅延加算は符号なし整数で保持し、値を返すときに符号を戻す。
削除した辺やノードの領域を再利用するため、領域は操作数によらず $O(N)$。
