---
title: 配列の点更新・区間内の種類数
documentation_of: //datastructure/range_statistics/point_set_range_distinct.cpp
---

## 説明
配列の点更新と、区間内の値の種類数クエリをオンラインで扱う。
代入する値を事前に登録する必要はない。

## できること
配列長を $N$ とする。

- `PointSetRangeDistinct<T> ds(const vector<T>& a)`
  配列 `a` から構築する。時間 $O(N\log^2 N)$、領域 $O(N\log N)$
- `void set(int i, const T& x)`
  位置 `i` の値を `x` に置き換える。期待 $O(\log^2 N)$
- `int count(int l, int r) const`
  半開区間 $[l,r)$ に含まれる値の種類数を返す。期待 $O(\log^2 N)$

## 使い方
`T` には `<` で比較できる型を使う。

```cpp
PointSetRangeDistinct<int> ds({1, 2, 1, 3});
int before = ds.count(0, 3);
ds.set(2, before + 1);
int after = ds.count(0, 3);
```

`before` は 2、`after` は 3 となる。

## 実装上の補足
同じ値の直前の出現位置をブロック単位で集計し、Fenwick 木と順序木で管理する。
