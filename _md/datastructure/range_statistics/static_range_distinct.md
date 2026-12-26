---
title: 静的区間の種類数
documentation_of: //datastructure/range_statistics/static_range_distinct.cpp
---

## 説明
更新のない配列について、指定した区間に含まれる値の種類数を求める。

## できること
配列長を $N$ とする。

- `StaticRangeDistinct<T> distinct(const vector<T>& values)`
  配列から構築する。$O(N\log N)$
- `int count(int l, int r) const`
  半開区間 `[l, r)` に含まれる値の種類数を返す。$O(\log N)$

## 使い方
`T` には `<` で比較できる型を使う。

```cpp
vector<long long> values = {1, 2, 1, 3};
StaticRangeDistinct<long long> distinct(values);
int kinds = distinct.count(1, 4);  // 3
```

他の2次元クエリ・区間統計との使い分けは[2次元クエリ・区間統計の選び方](../../guides/range_2d_and_statistics_guide.html)を参照。

## 実装上の補足
直前に同じ値が現れた位置を Wavelet Matrix に格納し、区間 `[l, r)` 内でその位置が `l` 未満の要素を数える。
全要素が相異なる場合と全要素が等しい場合は、Wavelet Matrix を作らずに各クエリに $O(1)$ で答える。
