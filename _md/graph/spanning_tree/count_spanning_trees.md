---
title: 無向グラフの全域木数
documentation_of: //graph/spanning_tree/count_spanning_trees.cpp
---

## 説明
無向グラフの全域木について、含まれる辺の重みの積を足し合わせる。
すべての重みを1にすると全域木の個数になる。

## できること
頂点数を $N$、辺数を $M$ とする。自己ループを無視し、葉を繰り返し除いた後のグラフで、次数が 3 以上の頂点の数を $K$ とする。

- `SpanningTreeEdge{u, v, weight}`
  頂点 `u`, `v` を結ぶ重み `weight` の辺。重みを省略すると1
- `mint count_spanning_trees(int n, const vector<SpanningTreeEdge>& edges)`
  $\sum_T\prod_{e\in T}w_e$ を返す。非連結なら0、1頂点なら1。時間 $O(N+M+K^3)$、追加領域 $O(N+K^2)$

## 使い方
`n >= 1`、頂点番号は `0` 以上 `n` 未満とする。`MOD` には素数を指定する。
平行辺はそれぞれ別の選択肢として数え、自己ループは無視する。
重みには0や負数も使える。総和が `MOD` の倍数なら、連結でも0を返す。

```cpp
vector<SpanningTreeEdge> edges{ {0, 1}, {1, 2}, {2, 0} };
mint count = count_spanning_trees(3, edges);
edges[0].weight = 2;
mint weighted_sum = count_spanning_trees(3, edges);
```

この例では `count` は3、`weighted_sum` は5になる。

## 実装上の補足
葉を除いた後、次数 2 の頂点が連なる道について、全辺を使う場合と 1 辺だけ除く場合の重みを求める。
1 辺だけ除く場合の重みの総和が 0 なら両端を縮約し、それ以外は道を 1 本の辺に置き換える。
残ったグラフに行列木定理を適用し、`matrix_determinant` で行列式を求める。
