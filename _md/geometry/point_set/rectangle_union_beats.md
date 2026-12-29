---
title: 長方形和集合面積(Segment Tree Beats)
documentation_of: //geometry/point_set/rectangle_union_beats.cpp
---

## 説明
軸に平行な `int` 座標の長方形の和集合の面積を求める。
64 ビット座標や浮動小数点数座標を扱う場合は [長方形和集合面積](area_of_union_of_rectangles.cpp.html) を使う。

## できること
登録した長方形の個数を $N$ とする。端点を $2N$ 個扱うため、$N \le 2^{30}-1$ とする。

- `RectangleUnionBeats solver`
  空の solver を作る。$O(1)$
- `void add_rectangle(int l, int d, int r, int u)`
  半開長方形 $[l, r) \times [d, u)$ を追加する。$l \ge r$ または $d \ge u$ なら無視する。償却 $O(1)$
- `uint64_t solve() const`
  和集合の面積を返す。時間 $O(N\log N)$、作業領域 $O(N)$

## 使い方
```cpp
RectangleUnionBeats solver;
solver.add_rectangle(0, 0, 3, 2);
solver.add_rectangle(1, 1, 4, 3);
auto area = solver.solve();  // 10
```

## 実装上の補足
長方形を左端の昇順に処理する。圧縮した $y$ 座標で区切った各帯の高さを重み、覆った最大右端を値として、[区間 chmax と重み付き和の増分](../../datastructure/segmenttree/weighted_range_chmax.cpp.html) を使う。左端を `floor` に指定して右端で更新すると、隙間を除いた面積の増分が得られる。

座標圧縮の際に、各長方形が覆う帯の本数を合計する。合計が $8N$ 以下なら配列を直接更新する。
