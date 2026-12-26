---
title: トポロジカルソート(Topological Sort)
documentation_of: //graph/directed/topological_sort.cpp
---

## 説明
有向グラフのトポロジカル順序を求める。
閉路があるときは空配列を返す。

## できること
頂点数を $N$、辺数を $M$ とする。

- `vector<int> topological_sort(const vector<vector<int>>& g)`
  DFS の帰りがけ順を反転したトポロジカル順序を返す。DAG でなければ空配列を返す。
  時間 $O(N+M)$、領域 $O(N)$。
- `vector<int> topological_sort_lexmin(const vector<vector<int>>& g)`
  頂点番号列が辞書順最小となるトポロジカル順序を返す。DAG でなければ空配列を返す。
  時間 $O(M+N\log N)$、領域 $O(N)$。
  すべての辺が小さい番号から大きい番号に向かうときは $O(N+M)$ 時間で返す。

## 使い方
`v` から `to` への辺は `g[v]` に `to` を追加して表す。
辞書順最小の順序が必要なら `topological_sort_lexmin(g)` を使う。
平行辺を扱え、自己ループは閉路と判定する。空グラフの返り値も空配列となる。

```cpp
vector<vector<int>> g(3);
g[2].push_back(0);
g[2].push_back(1);
auto order = topological_sort(g);
auto lexmin = topological_sort_lexmin(g);  // {2, 0, 1}
```

## 実装上の補足
`topological_sort` はスタックを使い、隣接リストの順に DFS を進める。
`topological_sort_lexmin` は入次数が $0$ の頂点を min-heap で管理する。各頂点の入次数が `int` に収まるときに使う。
