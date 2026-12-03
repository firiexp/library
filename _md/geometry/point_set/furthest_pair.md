---
title: 最遠点対
documentation_of: //geometry/point_set/furthest_pair.cpp
---

## 説明
整数点集合または構築済みの凸包から、距離が最大の2点の添字を返す。

## できること
同距離の組が複数ある場合は任意の1組を返す。

- `pair<int, int> furthest_pair(const vector<IntPoint>& points)`
  最遠点対を元の入力内の異なる2つの添字で返す。入力の点数 $N$ は2以上とする。時間 $O(N\log N)$、追加領域 $O(N)$
- `pair<int, int> furthest_pair_convex(const vector<IntPoint>& hull)`
  最遠点対を凸包内の異なる2つの添字で返す。0〜1頂点なら `{-1, -1}`。凸包の頂点数を $H$ として時間 $O(H)$、追加領域 $O(1)$

## 使い方
点列は未整列のまま渡せる。各座標は $|x|, |y| \le 10^{18}$ とする。
重複点や全点が共線の場合も扱う。全点が一致する場合は `{0, 1}` を返す。

```cpp
vector<IntPoint> points = { {1, 2}, {3, 6}, {2, 1}};
auto [i, j] = furthest_pair(points);
```

`furthest_pair_convex` には `convex_hull<false>(points)` で得た凸包を渡す。開始頂点は任意。

元の入力添字が必要な場合は、`convex_hull_indices<false>` の返却列に対応付ける。

```cpp
auto ids = convex_hull_indices<false>(points);
vector<IntPoint> hull;
for (int id : ids) hull.push_back(points[id]);
auto [u, v] = furthest_pair_convex(hull);
int i = ids[u], j = ids[v];
```

## 実装上の補足
点集合から凸包を構築し、回転キャリパー法で最遠点対を求める。
外積と距離の二乗は `__int128` で計算する。
