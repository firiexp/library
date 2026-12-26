---
title: LowLink
documentation_of: //graph/connectivity/lowlink.cpp
---

## 説明
無向グラフの関節点と橋を列挙する。非連結グラフや多重辺も扱う。

## できること
頂点数を $V$、辺数を $E$ とする。自己ループを除いた辺数の2倍が `int` に収まる必要がある。

- `LowLink g(n)`
  `n` 頂点のグラフを作る。$O(V)$
- `LowLink g(const vector<vector<int>>& adj)`
  [隣接リスト](../../guides/connectivity.html)から構築する。各辺は両端に 1 回ずつ、自己ループは同じ頂点に 2 回入れる。$O(V+E)$
- `void add_edge(int u, int v)`
  無向辺を追加する。自己ループは無視する。償却 $O(1)$
- `void build()`
  全連結成分の関節点と橋を求める。時間・領域 $O(V+E)$
- `bool is_bridge(int u, int v) const`
  辺で結ばれた頂点 `u` と `v` の間の辺が橋なら `true` を返す。$O(1)$
- `cut[v]`
  頂点 `v` が関節点なら `1`、それ以外は `0`
- `articulation`
  関節点の頂点番号を昇順に並べた列
- `bridge`
  橋の列。各辺は `(min(u, v), max(u, v))` で表し、列全体は辞書順に並ぶ
- `ord[v]` / `low[v]`
  DFS の訪問順と、`v` の部分木から木辺を下り、後退辺を高々1本使って到達できる頂点の最小訪問順
- `par[v]`
  DFS 木の親。根なら `-1`
- `bool is_cut_vertex(int v) const`
  頂点 `v` が関節点なら `true` を返す。$O(1)$

## 使い方
辺を追加して `build()` を呼ぶ。関節点は `articulation`、橋は `bridge` から順に取り出せる。

```cpp
LowLink g(4);
g.add_edge(0, 1);
g.add_edge(1, 2);
g.add_edge(2, 0);
g.add_edge(2, 3);
g.build();
bool cut = g.cut[2];              // true
bool bridge = g.is_bridge(2, 3);  // true
```

## 実装上の補足
反復 DFS で親と LowLink の値を求め、橋を小さい方の端点ごとにまとめる。
各頂点で親に向かう橋は高々1本なので、子に向かう橋の列にその1本を挿入すると辞書順に並ぶ。
