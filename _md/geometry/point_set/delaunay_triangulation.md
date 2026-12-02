---
title: 整数座標点群のドロネー三角形分割
documentation_of: //geometry/point_set/delaunay_triangulation.cpp
---

## 説明
平面上の整数点群をドロネー三角形分割し、辺と三角形を入力の頂点番号で列挙する。

## できること
点数を $N$ とする。各座標の絶対値は $10^9$ 以下とする。

- `DelaunayTriangulation delaunay_triangulation(const vector<IntPoint> &points)`
  ドロネー三角形分割を求める。同じ座標の点をまとめる。共円点によって分割が一意に定まらない場合は、そのうちの1つを返す。$O(N \log N)$

返り値の頂点番号は `points` の 0 始まりの添字を表す。

- `representative[i]` は、点 `i` と同じ座標を持つ点の最小の頂点番号。
- `edges` は代表点を結ぶ無向辺の配列。各辺を `(u, v)`（`u < v`）で1回ずつ返す。全点が共線なら直線上で隣り合う代表点を結ぶ。
- `triangles` は各三角形の3頂点を反時計回りに並べた配列。全点が共線なら空になる。

## 使い方
```cpp
vector<IntPoint> points = { {0, 0}, {4, 0}, {0, 3}, {1, 1} };
auto mesh = delaunay_triangulation(points);
int faces = mesh.triangles.size();  // 3
auto [a, b, c] = mesh.triangles.front();
auto area2 = cross_i128(points[a], points[b], points[c]);
```
