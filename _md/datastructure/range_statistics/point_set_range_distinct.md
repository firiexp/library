---
title: 配列の点更新・区間内の種類数
documentation_of: //datastructure/range_statistics/point_set_range_distinct.cpp
---

## 説明
配列の点更新と、区間内の値の種類数クエリをオンラインで扱う。
代入する値を事前に登録する必要はない。

## できること
配列長を $N$ とする。`T` が 64 ビット以下の整数型のときは検索にハッシュ表を使い、構築と更新の時間を期待値で示す。

- `PointSetRangeDistinct<T> ds(const vector<T>& a)`
  配列 `a` から構築する。時間・領域ともに $O(N\log N)$
- `void set(int i, const T& x)`
  位置 `i` の値を `x` に置き換える。償却 $O(\log^2 N)$
- `int count(int l, int r) const`
  半開区間 $[l,r)$ に含まれる値の種類数を返す。$O(\log^2 N)$

## 使い方
`T` には `<` で比較できる型を使う。

```cpp
PointSetRangeDistinct<int> ds({1, 2, 1, 3});
int before = ds.count(0, 3);  // 2
ds.set(2, before + 1);
int after = ds.count(0, 3);   // 3
```

## 実装上の補足
各値の出現位置を圧縮二分トライで管理し、直前出現位置をブロック単位の Fenwick 木または圧縮二分トライで集計する。
`T` が 64 ビット以下の整数型なら値から出現位置集合への対応にハッシュ表、それ以外では `map` を使う。
