---
title: 最小包含円
documentation_of: //geometry/point_set/minimum_enclosing_circle.cpp
---

## 説明
整数座標の点集合を含む最小の円と、その円周上にある全入力点を求める。
包含・円周判定は整数演算で行い、EPS を使わない。

## できること
入力点数を $N$ とする。

- `minimum_enclosing_circle(const vector<IntPoint>& points, uint64_t seed = random_device{}())`
  最小包含円を `optional<MinimumEnclosingCircleResult>` で返す。空入力なら `nullopt`。
  座標は $|x|, |y| \le 10^9$ とする。期待 $O(N)$ 時間、最悪 $O(N^3)$ 時間、$O(N)$ 領域。
- `result.center.x`, `result.center.y`, `result.radius`
  中心座標と半径の近似値。型は `long double`。1点または同一点だけなら半径0。
- `result.boundary_indices`
  円周上にある入力点の0-indexedの添字を昇順に並べた列。同じ座標も添字ごとに含む。

## 使い方
```cpp
vector<IntPoint> points{ {0, 0}, {2, 0}, {1, 1} };
auto circle = minimum_enclosing_circle(points);
long double radius = circle->radius;
vector<int> boundary = circle->boundary_indices;
```

乱択の順序を再現するには第2引数に `seed` を指定する。期待計算量は乱択の順序に関するもので、特定の `seed` に対する最悪時間の保証ではない。

## 実装上の補足
入力の一部から最小包含円を作り、円の外に点があれば中心から最も遠い点を加えて円を作り直す。
一定回数で全点が収まらなければ、全点をランダムな順に処理する逐次追加法を使う。
中心と半径を求めるときだけ浮動小数点数を使う。
