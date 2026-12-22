---
title: 01-BFS
documentation_of: //graph/shortest_path/bfs01.cpp
---

## 説明
辺重みが `0` または `1` のグラフで単一始点最短路を求める。

## できること
頂点数を $V$、辺数を $E$ とする。

- `vector<T> bfs01(int s, const vector<vector<edge<T>>>& G)`
  始点 `s` から各頂点への最短距離を返す。到達不能な頂点は `INF<T>`。時間 $O(V+E)$、追加領域 $O(V)$

## 使い方
隣接リスト `G` を作り、各辺のコストに `0` か `1` を入れて `bfs01(s, G)` を呼ぶ。
有限距離は `INF<T>` 未満とする。
`T` は整数からの構築とコピー、代入、`+`、`==`、`<=` ができる型を使う。

```cpp
vector<vector<edge<int>>> G(n);
G[u].emplace_back(v, 0);
G[v].emplace_back(u, 1);
auto dist = bfs01(0, G);
```

## 実装上の補足
両端キューで距離ごとに探索し、重み `0` の辺で更新した頂点は先頭に、重み `1` の辺で更新した頂点は末尾に追加する。
古い候補は取り出したときに捨て、到達した各頂点の隣接辺を 1 回だけ調べる。
