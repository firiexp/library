---
title: 三角形に含まれる点の数クエリ
documentation_of: //geometry/polygon/count_points_in_triangle.cpp
---

## 説明
整数点列 $A$ と $B$ を固定し、$A$ のうちの任意の3点が作る三角形の内部に $B$ の点がいくつあるかを高速に求める。

## できること
$N$ を $A$ の点の数、$M$ を $B$ の点の数とする。

- `CountPointsInTriangle triangles(a, b)`
  点列 $A, B$ を受け取って前計算する。各座標の絶対値は $10^{18}$ 以下とする。構築時間 $O(N(N+M)\log(N+M))$、領域 $O(N^2+M)$
- `int count(int i, int j, int k) const`
  $A$ の `i, j, k` で指定した三角形の内部にある点の個数を返す。辺上の点（頂点を含む）は除く。頂点の順序は任意。3点が同一直線上にある場合や、2点以上の座標が一致する場合は0を返す。$O(1)$

## 使い方
```cpp
vector<IntPoint> a = { {0, 0}, {6, 0}, {0, 6}, {6, 6} };
vector<IntPoint> b = { {1, 1}, {2, 1}, {4, 5}, {5, 4}, {2, 3} };
CountPointsInTriangle triangles(a, b);
int first = triangles.count(0, 1, 2);   // 3
int second = triangles.count(1, 3, 2);  // 2
```
