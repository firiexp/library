---
title: 2頂点間の最短路復元(Dijkstra法)
documentation_of: //graph/shortest_path/dijkstra_to.cpp
---

## 説明
非負整数の重みを持つ有向グラフで、始点から終点までの最短距離と、最短路を構成する辺の ID 列を求める。

## できること
頂点数を $N$、辺数を $M$、距離の値を表すビット数を $B$ とする。

- `pair<T, vector<int>> dijkstra_to(int s, int t, int n, const vector<edge<T>>& edges)`
  `n` 頂点のグラフで、`s` から `t` までの最短距離と通る順に並べた辺の ID 列を返す。到達不能なら `{INF<T>, {}}`、始点と終点が同じなら `{0, {}}` を返す。時間 $O(N+MB)$、領域 $O(N+M+B)$。

GCC・Clang 以外では時間 $O(N+MB^2)$。

## 使い方
終点が1つに決まっていれば、距離が確定した時点で探索を打ち切れる。同じ始点から複数の終点への経路を求めるときは `dijkstra_restore(s, n, edges)` を使う。

`T` は `int` または `long long` とし、有限の最短距離は `INF<T>` 未満とする。辺の ID は `edges` の添字で、多重辺を区別できる。

```cpp
vector<edge<long long>> edges = { {0, 1, 8}, {0, 1, 2}, {1, 2, 3} };
auto [cost, ids] = dijkstra_to(0, 2, 3, edges);  // cost = 5, ids = {1, 2}
```

## 実装上の補足
Dijkstra 法の探索中に候補が増えると、二分ヒープから Radix Heap に切り替える。
最短路が複数あるときは、そのうちの 1 つを返す。
