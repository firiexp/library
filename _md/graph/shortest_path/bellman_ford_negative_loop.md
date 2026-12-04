---
title: Bellman-Ford法(負閉路伝播)
documentation_of: //graph/shortest_path/bellman_ford_negative_loop.cpp
---

## 説明
負辺を含む有向グラフで単一始点最短路を求め、負閉路を通ることで距離をいくらでも小さくできる頂点を識別する。

## できること
頂点数を $V$、辺数を $E$ とする。

- `vector<T> bellman_ford_negative_loop(int s, int n, const vector<edge<T>> &edges)`
  頂点数 `n`、有向辺の列 `edges` のグラフで、始点 `s` から各頂点への最短距離を返す。未到達の頂点は `INF<T>`、始点から到達できる負閉路上の頂点と、そこから到達できる頂点は `-INF<T>`。時間 $O(VE)$、追加領域 $O(V+E)$

## 使い方
辺は `edge<T>{from, to, cost}` で与える。最短距離が `±INF<T>` と重ならない型を選ぶ。

```cpp
vector<edge<long long>> edges = {
    {0, 1, 2}, {1, 1, -1}, {1, 2, 3}, {0, 3, 4}
};
auto dist = bellman_ford_negative_loop(0, 5, edges);  // {0, -INF, -INF, 4, INF}
```

## 実装上の補足
最大 $V-1$ 回緩和し、途中で更新が止まれば終了する。まだ緩和できる辺があるときだけ隣接リストを作り、それらの辺の行き先から探索する。
