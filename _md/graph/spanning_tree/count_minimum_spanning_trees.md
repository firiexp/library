---
title: 無向グラフの最小全域木数
documentation_of: //graph/spanning_tree/count_minimum_spanning_trees.cpp
---

## 説明
無向グラフで、最小全域木の個数を求める。
平行辺はそれぞれ別の辺として数え、自己ループは無視する。

## できること
頂点数を $N$、辺数を $M$ とする。コストごとに、それより安い辺でつながる頂点を縮約する。
同じコストの辺が作る連結成分のうち、全域木数を行列式で求めるものの頂点数を $k_1,k_2,\ldots$ とする。

- `mint count_minimum_spanning_trees(int n, vector<KruskalEdge<T>> edges)`
  最小全域木の個数を素数 `MOD` で割った余りを返す。非連結なら $0$ を返す。
  $N$ は $1$ 以上、$M$ は `INT_MAX` 以下、頂点番号は $0$ 以上 $N$ 未満とする。
  コストの `<` は狭義弱順序をなし、この順序で同値のときに限り `==` が真になるとする。
  時間 $O(N+M\log(M+1)+\sum_i k_i^3)$。64 bit 以下の整数コストなら時間 $O(N+M\alpha(N)+\sum_i k_i^3)$。$\alpha$ はアッカーマン関数の逆関数。
  作業領域 $O(N+M+\max_i k_i^2)$

## 使い方
`KruskalEdge<T>` に両端の頂点番号とコストを渡す。

```cpp
vector<KruskalEdge<int>> edges{ {0, 1, 1}, {1, 2, 2}, {2, 0, 2} };
mint count = count_minimum_spanning_trees(3, edges);  // 2
```

## 実装上の補足
64 bit 以下の整数コストで辺数が $1024$ 以上なら、Kruskal 法と共通のソート処理を使う。辺がすでにコスト順に並んでいればそのまま使い、通常は基数ソートで並べる。

縮約後に閉路がなければ、そのコストの辺の選び方は1通り。平行辺は本数を重みとする1本の辺にまとめる。
まとめた結果が木なら各辺の重みの積を求め、ほかの成分は `count_spanning_trees` で数える。
