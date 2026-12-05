---
title: ブロックカット木(Block-Cut Tree)
documentation_of: //graph/connectivity/block_cut_tree.cpp
---

## 説明
無向グラフの二重連結成分と関節点から block-cut tree を作る。成分ノードと関節点ノードの二部森になる。

## できること
元グラフの頂点数を $V$、辺数を $E$ とする。

- `BlockCutTree g(n)`
  頂点数 `n` のグラフを作る。$O(V)$
- `void add_edge(int u, int v)`
  無向辺を追加する。自己ループは無視する。償却 $O(1)$
- `int build()`
  block-cut tree を構築し、ノード数を返す。$O(V+E)$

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
