---
title: ユークリッド最小全域木
documentation_of: //geometry/point_set/euclidean_mst.cpp
---

## 説明
平面上の整数点を、辺のユークリッド距離の総和が最小になる木で結ぶ。

## できること
点数を $N$ とする。各座標には `long long` の全範囲を使える。

- `vector<pair<int, int>> euclidean_mst(const vector<IntPoint> &points)`
  最小全域木の各辺を `points` の $0$ 始まりの添字の組 `(u, v)`（`u < v`）で返す。同じ座標に複数の点があれば、頂点番号が最小の点から残りの各点へ長さ $0$ の辺を張る。$O(N\log N)$

## 使い方
辺の長さを合計する。次の例では約 $6.813$ になる。

```cpp
vector<IntPoint> points = { {0, 0}, {4, 0}, {0, 3}, {1, 1} };
long double length = 0;
for (auto [u, v] : euclidean_mst(points)) {
    long double x = points[u].x, y = points[u].y;
    length += hypot(x - points[v].x, y - points[v].y);
}
```

## 実装上の補足
ドロネー三角形分割の辺に Kruskal 法を適用する。辺の長さは距離の 2 乗で比較し、全点が共線なら直線上で隣り合う点を結ぶ。
