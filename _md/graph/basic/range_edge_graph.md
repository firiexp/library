---
title: 区間への辺を圧縮するグラフ
documentation_of: //graph/basic/range_edge_graph.cpp
---

## 説明
頂点から区間、区間から頂点、区間から区間への有向辺を、補助頂点を使って圧縮する。
元の頂点番号 `0..n-1` を保ち、既存の最短路ライブラリに渡せる隣接リストを返す。

## できること
元の頂点数を $N$ とする。

- `RangeEdgeGraph<T> rg(n)`
  元の頂点数が `n` のグラフを作る。`0 <= n <= INT_MAX / 3` とする。$O(N)$
- `rg.add_edge(u, v, w)`
  重み `w` の有向辺 `u -> v` を追加する。償却 $O(1)$
- `rg.add_to_range(u, l, r, w)`
  `u` から区間 `[l, r)` の全頂点へ重み `w` の辺を追加する。償却 $O(\log N)$
- `rg.add_from_range(l, r, v, w)`
  区間 `[l, r)` の全頂点から `v` へ重み `w` の辺を追加する。償却 $O(\log N)$
- `rg.add_range_to_range(l1, r1, l2, r2, w)`
  区間 `[l1, r1)` の各頂点から区間 `[l2, r2)` の各頂点へ、重み `w` の有向辺を追加する。両区間が空でなければ補助頂点を 1 個追加する。償却 $O(\log N)$
- `rg.graph()`
  `const vector<vector<edge<T>>>&` を返す。補助頂点も含む。$O(1)$

## 使い方
区間は `0 <= l <= r <= n` の半開区間とし、空区間の追加は何もしない。
重みにはコピー可能で `T(0)` を表せる型 `T` を使う。
重複辺、自己辺、重なる区間も扱う。補助頂点を含めた頂点数は `int` に収める。

```cpp
RangeEdgeGraph<long long> rg(5);
rg.add_to_range(0, 1, 3, 5);
rg.add_range_to_range(1, 3, 3, 5, 7);
auto dist = dijkstra(0, rg.graph());  // dist[4] == 12
```

結果の先頭 `n` 要素が元頂点への距離となる。

## 実装上の補足
向きの異なる 2 本のセグメント木が元の頂点を葉として共有する。全区間はセグメント木の根だけで表す。
辺追加の回数を $Q$ とすると、生成するグラフは $O(N+Q)$ 頂点、$O(N+Q\log N)$ 辺となる。
