---
layout: page
title: 幾何ライブラリの選び方（実数系 vs 整数系）
---

# 幾何ライブラリの選び方（実数系 vs 整数系）

幾何ライブラリは、浮動小数点数 `Point` を中心とした実数系（[`geometry.cpp`](../geometry/basic/geometry.cpp.html)）と、誤差のない `IntPoint` を中心とした整数系（[`int_point.cpp`](../geometry/basic/int_point.cpp.html)）に分かれている。
入力座標が整数で誤差を避けたい問題では、整数系を優先して選ぶ。

## 実数系 vs 整数系の対応表

| やりたいこと | 整数系（誤差なし・優先） | 実数系（浮動小数点数） |
|---|---|---|
| 点・外積・内積・CCW | [`int_point.cpp`](../geometry/basic/int_point.cpp.html) | [`geometry.cpp`](../geometry/basic/geometry.cpp.html) |
| 偏角ソート | [`argsort.cpp`](../geometry/basic/argsort.cpp.html)（`IntPoint` / `array<ll, 2>`） | `atan2` 等 |
| 線分交差判定（2 本） | [`segment_intersection.cpp`](../geometry/basic/segment_intersection.cpp.html) | [`geometry.cpp`](../geometry/basic/geometry.cpp.html)（`intersect`） |
| 線分交差ペア探索（$N$ 本） | [`any_segment_intersection.cpp`](../geometry/basic/any_segment_intersection.cpp.html) | — |
| 凸包・凸多角形包含判定 | [`convex_hull.cpp`](../geometry/convex/convex_hull.cpp.html) | [`geometry.cpp`](../geometry/basic/geometry.cpp.html)（`convex_hull`, `contains_convex`） |
| 凸多角形の極値方向（内積最大） | [`convex_hull_support.cpp`](../geometry/convex/convex_hull_support.cpp.html) | — |
| 凸包層分解（Convex Layers） | [`convex_layers.cpp`](../geometry/convex/convex_layers.cpp.html) | — |
| 凸多角形のミンコフスキー和 | [`minkowski_sum.cpp`](../geometry/convex/minkowski_sum.cpp.html) | — |
| 一般多角形の包含判定 | [`polygon_contains.cpp`](../geometry/polygon/polygon_contains.cpp.html) | [`geometry.cpp`](../geometry/basic/geometry.cpp.html)（`contains`） |
| 多角形の格子点数 | [`polygon_lattice_points.cpp`](../geometry/polygon/polygon_lattice_points.cpp.html) | — |
| 三角形内の点数クエリ | [`count_points_in_triangle.cpp`](../geometry/polygon/count_points_in_triangle.cpp.html) | — |
| 最近点対（Closest Pair） | [`closest_pair.cpp`](../geometry/point_set/closest_pair.cpp.html) | [`geometry.cpp`](../geometry/basic/geometry.cpp.html)（`closest_pair`） |
| 最遠点対（キャリパー法） | [`furthest_pair.cpp`](../geometry/point_set/furthest_pair.cpp.html) | [`geometry.cpp`](../geometry/basic/geometry.cpp.html)（`diameter`） |
| ドロネー三角形分割・EMST | [`delaunay_triangulation.cpp`](../geometry/point_set/delaunay_triangulation.cpp.html)・[`euclidean_mst.cpp`](../geometry/point_set/euclidean_mst.cpp.html) | — |
| ボロノイ図・半平面交差 | [`voronoi_diagram.cpp`](../geometry/point_set/voronoi_diagram.cpp.html)（入力は `IntPoint`、出力は `Polygon`） | [`half_plane_intersection.cpp`](../geometry/convex/half_plane_intersection.cpp.html) |
| 円・接線・円交点・凸多角形切断 | — | [`geometry.cpp`](../geometry/basic/geometry.cpp.html) |
| 最小包含円 | — | [`minimum_enclosing_circle.cpp`](../geometry/point_set/minimum_enclosing_circle.cpp.html) |
| 長方形の和集合（面積・周長） | [`area_of_union_of_rectangles.cpp`](../geometry/point_set/area_of_union_of_rectangles.cpp.html)・[`rectangle_union_beats.cpp`](../geometry/point_set/rectangle_union_beats.cpp.html)・[`perimeter_of_union_of_rectangles.cpp`](../geometry/point_set/perimeter_of_union_of_rectangles.cpp.html) | — |
| 3 次元幾何・双対グラフ・積分 | — | [`geometry3d.cpp`](../geometry/basic/geometry3d.cpp.html)・[`dualgraph.cpp`](../geometry/polygon/dualgraph.cpp.html)・[`polygon_integral.cpp`](../geometry/polygon/polygon_integral.cpp.html) |

### 併用時の注意
- `geometry.cpp` と整数系ファイル群（`convex_hull.cpp`・`closest_pair.cpp` 等）には同名関数（`convex_hull`, `contains_convex`, `closest_pair`）があるが、引数型が異なる（`Polygon` vs `vector<IntPoint>`）ためオーバーロードで区別される。
- 長方形の和集合面積は、静的な一括計算なら [`area_of_union_of_rectangles.cpp`](../geometry/point_set/area_of_union_of_rectangles.cpp.html)（または Segment Tree Beats 版 [`rectangle_union_beats.cpp`](../geometry/point_set/rectangle_union_beats.cpp.html)）を使う。
