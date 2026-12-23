---
title: ユークリッド最小全域木
documentation_of: //geometry/point_set/euclidean_mst.cpp
---

## 説明
平面上の整数点を、辺のユークリッド距離の総和が最小になる木で結ぶ。

## できること
点数を $N$ とする。各座標の絶対値は $10^9$ 以下とする。

- `vector<pair<int, int>> euclidean_mst(const vector<IntPoint> &points)`
  最小全域木の各辺を `points` の添字の組 `(u, v)`（`u < v`）で返す。同じ座標に複数の点があれば、頂点番号が最小の点から残りの各点へ長さ 0 の辺を張る。$O(N \log N)$

## 使い方
```cpp
vector<IntPoint> points = { {0, 0}, {4, 0}, {0, 3}, {1, 1} };
long double length = 0;
for (auto [u, v] : euclidean_mst(points)) {
    auto d = points[u] - points[v];
    length += hypotl(d.x, d.y);
}  // length は約 6.813
```

## 実装上の補足
ドロネー三角形分割では辺だけを列挙する。距離の2乗を整数で比較して Kruskal 法を適用する。
