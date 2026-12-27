---
title: 半平面共通部分(Half-Plane Intersection)
documentation_of: //geometry/convex/half_plane_intersection.cpp
---

## 説明
有向直線の左側半平面たちの共通部分を凸多角形で返す。

## できること
半平面の個数を $N$ とする。

- `Polygon half_plane_intersection(vector<Line> ls)`
  各 `Line(a, b)` の左側半平面の共通部分を返す。共通部分は有界または空とし、各直線の2点は異なる点とする。空または退化なら空配列。$O(N\log N)$

## 使い方
各制約を `Line(a, b)` で並べて渡す。
返す多角形の頂点は反時計回りに並ぶ。点や線分への退化は空配列で返す。

```cpp
vector<Line> ls;
ls.emplace_back(Point(0, 0), Point(1, 0));
ls.emplace_back(Point(1, 0), Point(1, 1));
ls.emplace_back(Point(1, 1), Point(0, 1));
ls.emplace_back(Point(0, 1), Point(0, 0));

Polygon poly = half_plane_intersection(ls);
```

## 実装上の補足
共通部分を長方形の内部に制限する場合は、その4辺を反時計回りの有向直線として入力に追加する。

- 各 `Line(a, b)` は `a -> b` の左側を残す向きで与える
- 交差判定は内部部品 `real_plane.cpp` の `EPS` を使う
- 偏角順に並べた半平面の配列を両端キューとして再利用し、整列後は線形時間で共通部分を求める
- 角度のソートには `EPS` を使わず、平行判定と同方向の制約の整理はソート後に行う
