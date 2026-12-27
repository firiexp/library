---
title: 整数座標点群のドロネー三角形分割
documentation_of: //geometry/point_set/delaunay_triangulation.cpp
---

## 説明
平面上の整数点をドロネー三角形分割し、辺と三角形を入力の頂点番号で列挙する。

## できること
点数を $N$、異なる座標の個数を $U$ とする。各座標には `long long` の全範囲を使える。

- `delaunay_triangulation(points, with_triangles = true)`
  同じ座標の点をまとめてドロネー三角形分割を求める。分割が一意でなければ、そのうちの 1 つを返す。`with_triangles = false` なら三角形の列挙を省く。両軸とも座標の最大値と最小値の差が $2^{31}-1$ 以下なら $O(N+U\log U)$、それ以外は $O(N\log N)$

## 使い方
`vector<IntPoint> points` を渡し、返り値を `DelaunayTriangulation mesh` で受け取る。頂点番号は `points` の $0$ 始まりの添字とする。

- `mesh.representative[i]` は点 `i` と同じ座標を持つ点の最小の頂点番号を表す。
- `mesh.edges` は代表点を結ぶ無向辺の配列。各辺を `(u, v)`（`u < v`）で 1 回ずつ返す。全点が共線なら直線上で隣り合う代表点を結ぶ。
- `mesh.triangles` は各三角形の 3 頂点を反時計回りに並べた配列。全点が共線の場合や `with_triangles = false` の場合は空になる。

```cpp
vector<IntPoint> points = { {0, 0}, {4, 0}, {0, 3}, {1, 1} };
auto mesh = delaunay_triangulation(points);
auto [a, b, c] = mesh.triangles.front();
long long area2 = cross_ll(points[a], points[b], points[c]);
```

## 実装上の補足
点を辞書順に並べ、分割統治法で処理する。外接円の内外は外積と内積を使い、整数のまま判定する。
