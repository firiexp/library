---
title: 凸多角形で切り取るボロノイ図
documentation_of: //geometry/point_set/voronoi_diagram.cpp
---

## 説明
凸多角形の中で、各母点が最近点になる領域（ボロノイセル）を求める。

## できること
母点の個数を $N$、境界の頂点数を $M$、返すセルの頂点数の合計を $K$ とする。

- `vector<Polygon> voronoi_diagram(const vector<IntPoint>& sites, const Polygon& boundary)`
  各母点 `sites[i]` のセルを反時計回りの頂点列として返す。同じ座標の母点には同じセルを返し、境界内で面積が `EPS` 未満のセルは空になる。母点の座標に重複がなければ $K = O(N + M)$。偏角順を保てる場合は $O(N\log N + M + K)$、丸め誤差で並べ直す場合は最悪 $O(N\log N + NM\log M + K)$

## 使い方
母点の各座標は絶対値 $10^9$ 以下とする。
境界には正の面積を持つ凸多角形を反時計回りに渡す。

```cpp
vector<IntPoint> sites = { {0, 0}, {4, 0}, {1, 3} };
Polygon boundary = { {-1, -1}, {5, -1}, {5, 4}, {-1, 4} };
auto cells = voronoi_diagram(sites, boundary);
```

## 実装上の補足
ドロネー三角形分割では辺だけを列挙する。隣り合う母点との垂直二等分線を使い、セルを半平面の共通部分として求める。
境界の辺数が隣接する母点の数に比べて多いときは各半平面の外側にある境界区間を二分探索で見つけて弦に置き換え、偏角順のまま垂直二等分線と併合する。
