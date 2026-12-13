---
title: 凸多角形で切り取るボロノイ図
documentation_of: //geometry/point_set/voronoi_diagram.cpp
---

## 説明
各点について、最も近い点の集合（ボロノイセル）を凸多角形の境界内で求める。

## できること
点の個数を $N$、境界の頂点数を $M$ とする。

- `vector<Polygon> voronoi_diagram(const vector<IntPoint>& sites, const Polygon& boundary)`
  各母点 `sites[i]` のセルを反時計回りの頂点列として返す。同じ座標の母点には同じセルを返し、境界内で面積が `EPS` 未満のセルは空になる。$O(N\log N + NM\log M)$

## 使い方
母点の各座標は絶対値 $10^9$ 以下とする。
境界には正の面積を持つ凸多角形を反時計回りに渡す。

```cpp
vector<IntPoint> sites = { {0, 0}, {4, 0}, {1, 3} };
Polygon boundary = { {-1, -1}, {5, -1}, {5, 4}, {-1, 4} };
auto cells = voronoi_diagram(sites, boundary);
```
