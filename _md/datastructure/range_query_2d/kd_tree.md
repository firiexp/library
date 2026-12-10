---
title: 2次元 kd 木
documentation_of: //datastructure/range_query_2d/kd_tree.cpp
---

## 説明
静的な重み付き2次元点集合に対し、最近傍点探索・距離以内の点列挙・矩形和クエリを処理する。

## できること
点の個数を $N$ とする。

- `KDTree<T> tree(points)`
  `KDTree<T>::Point{x, y, w}` の配列から構築する。平均 $O(N \log N)$
- `int nearest(Coord x, Coord y) const`
  点 $(x, y)$ に最も近い点の入力順の添字を返す。同距離が複数あればいずれか1点、点がなければ `-1`。最悪 $O(N)$
- `void enumerate_within(Coord x, Coord y, Distance radius_squared, F f) const`
  点 $(x, y)$ からのユークリッド距離の二乗が `radius_squared` 以下の各点について、入力順の添字を `f` に渡す。列挙順は未規定。コールバックの処理を除いて最悪 $O(N)$
- `T sum(Coord l, Coord d, Coord r, Coord u) const`
  半開長方形 $[l, r) \times [d, u)$ 内の点の重みの和を返す。最悪 $O(N)$

## 使い方

重みの型 `T` は `T{}` が加算の単位元となり、`+=` で和を求められるようにする。

```cpp
KDTree<long long> tree({ {1, 2, 5}, {3, 4, 7}, {5, 1, 2} });
int i = tree.nearest(2, 2);
long long weight = tree.sum(0, 0, 4, 5);
```
