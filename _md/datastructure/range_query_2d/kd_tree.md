---
title: 2次元 kd 木
documentation_of: //datastructure/range_query_2d/kd_tree.cpp
---

## 説明
静的な重み付き2次元点集合から最近傍点を探す。指定した範囲内の点を列挙したり、長方形内の点の重みの和を求めたりできる。

## できること
点の個数を $N$、列挙する点の個数を $K$ とする。
座標の型 `Coord` は `long long`。半径の二乗を指定する型 `Distance` は `__SIZEOF_INT128__` が定義されていれば `__int128_t`、それ以外では `long long` となる。

- `KDTree<T> tree(points)`
  `KDTree<T>::Point{x, y, w}` の配列から構築する。時間は平均 $O(N \log N)$、領域 $O(N)$
- `int nearest(Coord x, Coord y) const`
  点 $(x, y)$ に最も近い点の入力順の添字を返す。同距離が複数あればいずれか1点、点がなければ `-1`。最悪 $O(N)$
- `void enumerate_within(Coord x, Coord y, Distance radius_squared, F&& f) const`
  点 $(x, y)$ からのユークリッド距離の二乗が `radius_squared` 以下の各点について、入力順の添字を `f` に渡す。列挙順は未規定。`f` の処理を除き最悪 $O(N)$（`f` の呼び出しは $K$ 回）
- `void enumerate_rectangle(Coord l, Coord d, Coord r, Coord u, F&& f) const`
  半開長方形 $[l, r) \times [d, u)$ 内の点について、入力順の添字を `f` に渡す。列挙順は未規定。`f` の処理を除き $O(\sqrt{N}+K)$（`f` の呼び出しは $K$ 回）
- `T sum(Coord l, Coord d, Coord r, Coord u) const`
  半開長方形 $[l, r) \times [d, u)$ 内の点の重みの和を返す。整数の重みを使う場合は和が `T` に収まる必要がある。$O(\sqrt{N})$

## 使い方
重みの型 `T` は `T{}` が加算の単位元となり、`+=` で和を求められるようにする。

```cpp
KDTree<long long> tree({ {1, 2, 5}, {3, 4, 7}, {5, 1, 2} });
int i = tree.nearest(2, 2);
long long weight = tree.sum(0, 0, 4, 5);
vector<int> ids;
tree.enumerate_rectangle(0, 0, 4, 5, [&](int id) { ids.push_back(id); });
```

矩形内の点の重みの和 `weight` は12となり、`ids` には0と1が順不同で入る。

## 実装上の補足
分割する領域の縦横比に応じて、2段ごとに $x$ 軸と $y$ 軸を使う順序を決める。

AVX-512F が使えるときは、次の処理を並列化する。

- `sum` と `enumerate_rectangle` は、重みが 64 ビット整数なら最大8個の部分木をまとめて調べる。両軸とも座標の最大値と最小値の差が $2^{32}-2$ 以下なら、最小値からの差を 32 ビットで保持し、最大16個をまとめて調べる。
- `nearest(x, y)` は、すべての点 $(p, q)$ が $\max(|p-x|, |q-y|) < 2^{31}$ を満たすとき、32点の葉で8点ずつ距離を比べる。
