---
title: 凸多角形の指定方向との内積が最大の頂点
documentation_of: //geometry/convex/convex_hull_support.cpp
---

## 説明
固定した整数凸多角形に対し、指定方向との内積が最大になる頂点を求める。
方向を変えながら線形目的関数を最大化したり、射影区間の端点を求めたりする場合に使う。

## できること
凸包の頂点数 $H$ は `int` に収まる必要がある。
頂点は反時計回りに並べ、重複点と辺上の中間点を除く。開始頂点は任意で、末尾に先頭頂点を重ねない。
各座標と方向の各成分は符号付き $32$ ビット整数に、最大内積は `long long` に収まる必要がある。

- `ConvexHullSupport support(vector<IntPoint> hull)`
  凸包を保持し、辺の向きから頂点を探索するための索引を作る。時間・領域ともに $O(H)$
- `pair<long long, int> max_dot(IntPoint direction) const`
  `{最大内積, hull 内の頂点の添字}` を返す。同値ならいずれかの頂点を選ぶ。空なら `{0, -1}`、空でない凸包に零ベクトルを渡すと `{0, 0}` を返す。$O(\log H)$

## 使い方
点集合から使う場合は `convex_hull<false>(points)` で凸包を作る。

```cpp
vector<IntPoint> points = { {0, 0}, {3, 0}, {3, 2}, {0, 2}};
auto hull = convex_hull(points);
ConvexHullSupport support(hull);
auto [value, index] = support.max_dot({2, 1}); // 最大内積 8、頂点 (3, 2)
IntPoint vertex = hull[index];
```

元の点集合の添字が必要な場合は `convex_hull_indices<false>(points)` を使う。
返された添字列 `ids` の順に凸包を組み立てると、結果の `index` に対する元の添字は `ids[index]` になる。

方向 `-d` が条件を満たすときは、`support.max_dot(-d).first` の符号を反転すると方向 `d` への最小内積が得られる。

## 実装上の補足
凸包を最下点と最上点で分け、内積が増加から減少に転じる位置を二分探索する。
頂点が多いときは辺の偏角を区間に分けて探索範囲を絞る。最後は辺と方向の内積の符号を整数の積の比較で判定する。
