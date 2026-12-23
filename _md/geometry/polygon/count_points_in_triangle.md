---
title: 三角形に含まれる点の数クエリ
documentation_of: //geometry/polygon/count_points_in_triangle.cpp
---

## 説明
整数点列 `a` から選んだ3点を頂点とする三角形の内部に、整数点列 `b` の点がいくつあるかを求める。

## できること
`a` の点数を $N$、異なる座標の数を $U$、`b` の点数を $M$ とする。

- `CountPointsInTriangle triangles(a, b)`
  同じ座標の頂点をまとめ、各辺の下側と辺上の点数を前計算する。各座標の絶対値は $10^{18}$ 以下とする。構築時間 $O(N\log N+U(U+M)\log U)$、作業領域 $O(N+U^2)$
- `int count(int i, int j, int k) const`
  `a[i], a[j], a[k]` が作る三角形の内部にある `b` の点を重複も含めて数える。辺上の点（頂点を含む）は除く。頂点の順序は任意。3点が同一直線上にある場合や頂点が重なる場合は $0$ を返す。$O(1)$

## 使い方
```cpp
vector<IntPoint> a = { {0, 0}, {6, 0}, {0, 6}, {6, 6} };
vector<IntPoint> b = { {1, 1}, {2, 1}, {4, 5}, {5, 4}, {2, 3} };
CountPointsInTriangle triangles(a, b);
int first = triangles.count(0, 1, 2);   // 3
int second = triangles.count(1, 3, 2);  // 2
```

## 実装上の補足
偏角ソートと二分探索を使う。`b` を分割して処理するため、前計算では `b` 全体を複製しない。
