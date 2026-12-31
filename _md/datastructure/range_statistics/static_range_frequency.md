---
title: 静的区間の頻度クエリ
documentation_of: //datastructure/range_statistics/static_range_frequency.cpp
---

## 説明
更新のない配列で、指定した値が区間内に何回現れるかをオンラインで求める。

## できること
配列長を $N$ とする。

- `StaticRangeFrequency<T> f(const vector<T>& a)`
  配列 `a` から構築する。最悪 $O(N\log N)$ 時間、領域 $O(N)$
- `int freq(int l, int r, T x) const`
  半開区間 `[l, r)` での `x` の出現回数を返す。最悪 $O(\log N)$

## 使い方
`T` には `bool` を除く 64 ビット以下の整数型を使う。

```cpp
StaticRangeFrequency<int> f({4, 2, 4, 1, 4});
int a = f.freq(1, 5, 4); // 2
int b = f.freq(0, 2, 1); // 0
```

点更新も必要なら `PointSetRangeFrequency`、区間内の順位も必要なら `WaveletMatrix` を使う。

## 実装上の補足
ハッシュ値ごとに出現位置をまとめる。出現回数が多い値はビット列やブロック内の位置を使って数える。
異なる値のハッシュ値が等しい場合も、元の値を比較して区別する。
