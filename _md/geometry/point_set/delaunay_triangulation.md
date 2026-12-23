---
title: 整数座標点群のドロネー三角形分割
documentation_of: //geometry/point_set/delaunay_triangulation.cpp
---

## 説明
平面上の整数点群をドロネー三角形分割し、辺と三角形を入力の頂点番号で列挙する。

## できること
点数を $N$、異なる座標の個数を $U$ とする。各座標の絶対値は $10^9$ 以下とする。
点が2個以上あるとき、半辺の本数は全点が共線なら $2(U-1)$、共線でなければ最大 $6U-12$ で、`int` に収まる必要がある。

- `DelaunayTriangulation delaunay_triangulation(const vector<IntPoint> &points, bool with_triangles = true)`
  同じ座標の点をまとめてドロネー三角形分割を求める。共円点によって分割が一意に定まらない場合は、そのうちの1つを返す。`with_triangles = false` なら三角形の列挙を省く。領域は $O(N)$。時間は $N < 1024$ なら $O(N \log N)$、それ以外は $O(N + U \log U)$

返り値の頂点番号は `points` の 0 始まりの添字を表す。

- `representative[i]` は点 `i` と同じ座標を持つ点の最小の頂点番号。
- `edges` は代表点を結ぶ無向辺の配列。各辺を `(u, v)`（`u < v`）で1回ずつ返す。全点が共線なら直線上で隣り合う代表点を結ぶ。
- `triangles` は各三角形の3頂点を反時計回りに並べた配列。全点が共線の場合や `with_triangles = false` の場合は空になる。

## 使い方
```cpp
vector<IntPoint> points = { {0, 0}, {4, 0}, {0, 3}, {1, 1} };
auto mesh = delaunay_triangulation(points);
int faces = mesh.triangles.size();  // 3
auto [a, b, c] = mesh.triangles.front();
auto area2 = cross_i128(points[a], points[b], points[c]);
```

## 実装上の補足
点を辞書順に並べて分割統治法で処理する。大きな入力では座標の整列に安定基数ソートを使う。
外接円の内外は共通の辺に対する外積と内積を使い、`__int128` で判定する。
