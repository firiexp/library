---
title: 実数座標の点と直線
documentation_of: //geometry/internal/real_plane.cpp
---

## 説明
実数座標の幾何で使う内部部品。`geometry.cpp`、`half_plane_intersection`、`DualGraph` が共通で使う型と関数を定義する。

## 実装上の補足
`Point` は点またはベクトル、`Line` は有向直線、`Polygon` は点列を表す。座標の型は `double`。
`dot` と `cross` で内積と外積を、`area` で多角形の符号付き面積を求める。
