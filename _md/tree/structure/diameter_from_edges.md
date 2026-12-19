---
title: 木の直径 (辺集合から求める)
documentation_of: //tree/structure/diameter_from_edges.cpp
---

## 説明
重み付き木の辺の列から、直径の長さと最長経路の頂点列を求める。隣接リストを作らずに使える。

## できること
頂点数を $N$ とする。

- `pair<T, vector<int>> tree_diameter_from_edges(int n, const vector<tuple<int, int, T>>& edges)`
  直径の長さと、そのパス上の頂点列（複数ある場合は 1 つ）を返す。時間・領域 $O(N)$

## 使い方
頂点番号は 0-indexed とする。各辺は `(u, v, w)` の形で 1 回ずつ渡し、重み `w` は非負とする。

```cpp
vector<tuple<int, int, long long>> edges = { {0, 1, 4}, {1, 2, 7} };
auto [length, path] = tree_diameter_from_edges(3, edges); // length = 11, path = {0, 1, 2}
```

隣接リストがすでにある場合は `tree_diameter_weighted_path` も使える。

## 実装上の補足
各頂点の次数と辺番号の XOR から葉を順に削り、隣接頂点へ最長パスを集約する。
