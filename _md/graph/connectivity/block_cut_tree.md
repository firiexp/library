---
title: ブロックカット木(Block-Cut Tree)
documentation_of: //graph/connectivity/block_cut_tree.cpp
---

## 説明
無向グラフの二重連結成分と関節点から block-cut tree を作る。成分ノードと関節点ノードの二部森になる。

## できること
元グラフの頂点数を $V$、辺数を $E$ とする。自己ループを除いた辺数の 2 倍と、構築後の全ノード数がそれぞれ `int` に収まる必要がある。

- `BlockCutTree g(n)`
  頂点数 `n` のグラフを作る。$O(V)$
- `BlockCutTree g(const vector<vector<int>>& adj)`
  [隣接リスト](../../guides/connectivity.html)から構築する。各辺は両端に 1 回ずつ、自己ループは同じ頂点に 2 回入れる。$O(V+E)$
- `void add_edge(int u, int v)`
  無向辺を追加する。自己ループは無視する。償却 $O(1)$
- `int build()`
  block-cut tree を構築し、ノード数を返す。$O(V+E)$
- `auto component_vertices(int c) const`
  成分 `c` の頂点列を読み取り専用の範囲として返す。$O(1)$
- `vector<vector<int>> component_ids() const`
  各頂点が属する二重連結成分の番号を頂点ごとに昇順で返す。関節点には複数の番号が対応する。$O(V+E)$
- `bool is_cut_vertex(int v) const`
  頂点 `v` が関節点なら `true` を返す。$O(1)$

## 使い方
二重連結成分の個数を $B$（`block_count`）、全ノード数を $m$（`build()` の返り値）とする。成分ノードの番号は $[0,B)$、関節点ノードの番号は $[B,m)$。

- `tree[k]`
  block-cut tree 上の隣接ノード
- `nodes[k]`
  成分ノードならその二重連結成分に属する元頂点の列、関節点ノードならその関節点だけを含む列
- `id[v]`
  元頂点 `v` が対応する block-cut tree ノード番号。関節点なら専用ノード、そうでなければ属する成分ノード
- `rev[k]`
  `k` が関節点ノードなら元頂点番号、成分ノードなら `-1`
- `is_articulation[v]`
  `v` が関節点なら `true`

`nodes` の型を二次元の `vector` から変更した。
`nodes[k]` と `component_vertices(k)` は `auto` で受け取る。
各範囲は `begin()`、`end()`、`size()`、`empty()`、`operator[]` を備える。
`build` を呼び直すと以前の範囲は無効になる。

```cpp
BlockCutTree bct(4);
bct.add_edge(0, 1);
bct.add_edge(1, 2);
bct.add_edge(2, 0);
bct.add_edge(1, 3);
int m = bct.build();              // 3（成分 2 個 + 関節点 1 個）
bool cut = bct.is_cut_vertex(1);  // true
auto verts = bct.component_vertices(0);
```
