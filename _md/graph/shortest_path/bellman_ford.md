---
title: Bellman-Ford法
documentation_of: //graph/shortest_path/bellman_ford.cpp
---

## 説明
負辺を含む有向グラフで、始点からの最短距離や、始点から到達できる負閉路を求める。

## できること
頂点数を $V$、辺数を $E$ とする。各関数に始点 `s`、頂点数 `n`、有向辺の列 `edges` を渡す。

- `vector<T> bellman_ford(int s, int n, const vector<edge<T>> &edges)`
  各頂点への最短距離を返す。未到達の頂点は `INF<T>`。始点から到達できる負閉路があれば空配列を返す。$O(VE)$
- `vector<T> bellman_ford_negative_loop(int s, int n, const vector<edge<T>> &edges)`
  各頂点への最短距離を返す。始点から負閉路を経由して到達できる頂点は `-INF<T>`、未到達の頂点は `INF<T>`。$O(VE)$
- `vector<int> bellman_ford_negative_cycle(int s, int n, const vector<edge<T>> &edges)`
  始点から到達できる負閉路を1つ、辺の向きに沿った辺ID列（`edges` の添字）で返す。多重辺も区別し、負閉路がなければ空配列を返す。$O(VE)$

## 使い方
距離を返す関数では、有限の最短距離が `T` に収まり、番兵値 `±INF<T>` と重ならないようにする。

```cpp
vector<edge<long long>> edges = {
    {0, 1, 2}, {1, 1, -1}, {1, 2, 3}, {0, 3, 4}
};
auto dist = bellman_ford_negative_loop(0, 5, edges);  // {0, -INF, -INF, 4, INF}
auto cycle = bellman_ford_negative_cycle(0, 5, edges);  // {1}
```

グラフ全体から負閉路を探すには、始点を1つ追加し、そこから元の全頂点へ重み0の辺を張る。

## 実装上の補足
`T` が64ビット以下の整数型のときは、途中距離のオーバーフローを防ぐため `__int128` で計算する。
