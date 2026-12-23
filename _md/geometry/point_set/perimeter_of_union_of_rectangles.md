---
title: 長方形和集合の周長
documentation_of: //geometry/point_set/perimeter_of_union_of_rectangles.cpp
---

## 説明
軸に平行な長方形の和集合について、外周と穴の境界を合わせた長さを求める。
重複した辺や、隣り合う長方形の共有辺は数えない。

## できること
登録した長方形の個数を $N$ とする。
`int` が32ビットのとき、$N<2^{30}$ とし、上下端を座標圧縮してできる区間数を $2^{29}$ 以下とする。

- `PerimeterOfUnionOfRectangles<Coord, Length> solver`
  空の長方形集合を作る。座標型と集計型の既定は `long long`。$O(1)$
- `void add_rectangle(Coord l, Coord d, Coord r, Coord u)`
  半開長方形 $[l,r) \times [d,u)$ を追加する。`l >= r` または `d >= u` なら無視する。償却 $O(1)$
- `Length solve() const`
  和集合の周長を返す。時間 $O(N\log N)$、作業領域 $O(N)$

## 使い方
長方形を `add_rectangle` で登録してから `solve()` を呼ぶ。
座標型 `Coord` には大小と等値を比較できる型を使う。集計型 `Length` には `Coord` からの変換、加減算、乗算、大小比較が必要。
両軸の座標幅を $W,H$ とすると、`Length` には入力座標と $2N(W+H)$ を表せる型を選べばよい。

区間木の節点 `SegmentTree::Node` から `total` を削除した。
`apply(k, width, delta)` の `width` には節点 `k` が担当する葉の数を渡す。`apply` と `pull` は親の再計算が必要かどうかを返す。

## 実装上の補足
走査線法を使い、区間木で被覆長と被覆区間数を管理する。
同じ $x$ 座標では追加を削除より先に処理し、共有辺を周長から除く。
走査イベントの型 `Event` は面積の計算と共通の内部部品に移した。
