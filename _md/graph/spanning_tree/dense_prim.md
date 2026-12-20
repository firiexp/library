---
title: 密グラフの最小全域木(Prim法)
documentation_of: //graph/spanning_tree/dense_prim.cpp
---

## 説明
重み付き無向グラフの最小全域木を隣接行列や辺の重みを返す関数から求める。

## できること
頂点数を $N$、辺の重みの型を `T` とする。

- `PrimResult<T> dense_prim(int n, Weight&& weight, optional<T> absent = nullopt)`
  頂点 `i` と `j` を結ぶ辺の重みを `weight(i, j)` で求める。各頂点対での呼び出しは高々1回。呼び出しが $O(1)$ なら時間 $O(N^2)$、追加領域 $O(N)$
- `PrimResult<T> dense_prim(const vector<vector<T>>& a, optional<T> absent = nullopt)`
  隣接行列 `a` で辺の重みを与える。時間 $O(N^2)$、追加領域 $O(N)$

全域木があれば `exists = true`、重みの総和 `cost`、採用した辺の端点対の列 `edges` を返す。
非連結なら `exists = false`、`cost = 0`、`edges` は空になる。

## 使い方
密グラフや頂点対から辺の重みを計算できる完全グラフに使う。疎なグラフを辺リストで持っているときは `kruskal` が適している。

辺がないことを表す値は `absent` に指定する。省略するとすべての頂点対に辺があるとみなす。
重みは対称とし、負の重みも使える。

```cpp
vector<vector<int>> a = { {-1, 4, 1}, {4, -1, 2}, {1, 2, -1} };
auto tree = dense_prim(a, -1);
int cost = tree.cost;  // 3

vector<long long> x = {3, 10, 5};
auto line = dense_prim(3, [&](int i, int j) { return abs(x[i] - x[j]); });
long long total = line.cost;  // 7
```

## 実装上の補足
隣接行列で辺が少ないときは内部で Kruskal 法に切り替える。
