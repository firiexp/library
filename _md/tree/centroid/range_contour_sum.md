---
title: 木の頂点加算・距離区間和
documentation_of: //tree/centroid/range_contour_sum.cpp
---

## 説明
固定された重みなし木の頂点値を更新し、指定した頂点からの距離が範囲内にある頂点の値を合計する。
重心分解と距離ごとの BIT を使う。

## できること
頂点数を $V$ とする。

- `RangeContourSum(g, values)`
  無向木の隣接リスト `g` と `vector<long long>` の初期値から構築する。時間・領域は $O(V\log V)$
- `RangeContourSum(edges, values)`
  無向木の辺リスト `edges`（`vector<pair<int, int>>`）と各頂点の初期値から構築する。時間・領域は $O(V\log V)$
- `void add(int v, long long x)`
  頂点 `v` の値に `x` を加える。時間は $O(\log^2 V)$
- `long long query(int v, int l, int r) const`
  頂点 `v` からの距離が `[l, r)` に入る頂点の値を合計する。`l >= r` なら `0` を返す。時間は $O(\log^2 V)$

## 使い方
初期値は頂点ごとに1個ずつ与え、頂点番号は `0` 以上 `values.size()` 未満とする。
負の初期値・加算も使える。頂点値と返す和は `long long` に収まるものとする。
距離 $0$ は `v` 自身を含み、負の半径や木の直径を超える範囲は有効な距離へ切り詰める。
空の木は `RangeContourSum(vector<pair<int, int>>{}, {})` のように入力の型を指定して構築する。頂点を指定する操作は行わない。

```cpp
vector<pair<int, int>> edges = { {0, 1}, {1, 2}, {2, 3} };
RangeContourSum rcs(edges, {1, 2, 3, 4});
long long s1 = rcs.query(1, 0, 2);  // 6
rcs.add(2, 10);
long long s2 = rcs.query(1, 1, 3);  // 18
```

## 実装上の補足
重心分解の途中で各頂点から重心までの距離と枝を記録し、初期値を距離ごとに集めて BIT を線形構築する。
分解を1段進めるたびに成分の大きさは半分以下になるため、分解中の経路に沿って残す作業用の記録は合計 $2V$ 個未満で済む。

`query` では `v` から重心木を上り、各祖先で全体の和から `v` と同じ枝の和を引く。
枝が2本なら、反対側の枝の BIT だけでこの差を求められる。
重心自身の値は両方の距離 $0$ に入れ、重心からのクエリでは一度だけ数える。
BIT 内の加減算には `unsigned long long` を使う。
