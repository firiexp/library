---
title: 木の距離区間加算・頂点値取得
documentation_of: //tree/centroid/range_contour_add.cpp
---

## 説明
重みなしの静的な木で、ある頂点からの距離が指定範囲にある全頂点に加算し、各頂点の現在の値を取得する。

## できること
頂点数を $N$ とする。

- `RangeContourAdd contour(edges, values)`
  無向木の辺リスト `edges`（`vector<pair<int, int>>`）と各頂点の初期値 `values`（`vector<long long>`）から構築する。時間・領域は $O(N \log N)$
- `RangeContourAdd contour(g, values)`
  辺リストの代わりに隣接リスト `g`（`vector<vector<int>>`）から構築する。時間・領域は $O(N \log N)$
- `void add(int v, int l, int r, long long x)`
  頂点 `v` からの距離が `l` 以上 `r` 未満の全頂点に `x` を加える。$O(\log^2 N)$
- `long long get(int v) const`
  頂点 `v` の現在の値を返す。頂点値は `long long` に収まるものとする。$O(\log^2 N)$

## 使い方
頂点番号は 0-indexed とする。距離 $0$ は `v` 自身を含み、`l >= r` のときは何もしない。

```cpp
vector<pair<int, int>> edges = { {0, 1}, {1, 2}, {1, 3} };
RangeContourAdd contour(edges, {10, 20, 30, 40});
contour.add(0, 1, 3, 5);
contour.add(2, 0, 2, -3);
long long a = contour.get(1);  // 22
long long b = contour.get(3);  // 45
```

## 実装上の補足
各重心からの距離を添字とする差分 BIT に加算を記録する。更新元と取得先がその重心の同じ枝にあるときは、枝ごとの差分 BIT で重複分を打ち消す。
