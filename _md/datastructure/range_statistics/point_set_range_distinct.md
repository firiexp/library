---
title: 配列の点更新・区間内の種類数
documentation_of: //datastructure/range_statistics/point_set_range_distinct.cpp
---

## 説明
配列の点更新と、区間内の値の種類数クエリをオンラインで扱う。
代入する値を事前に登録する必要はない。

## できること
配列長を $N$ とする。`T` が整数型のときは検索にハッシュ表を使い、構築と更新の時間を期待値で示す。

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
各値の出現位置を圧縮二分トライで管理する。
各位置 $i$ について、同じ値が直前に現れた位置を $p_i$ とする。初出なら $p_i=-1$ とする。
$[l,r)$ 内で $p_i<l$ を満たす位置の個数が、区間内の値の種類数に等しい。
直前の出現位置をブロック単位で集計し、頻度表には Fenwick 木または圧縮二分トライを使う。
圧縮二分トライで頻度表を作るときは、同じ値が次に現れる位置をたどり、$p_i$ の昇順で要素を追加する。
