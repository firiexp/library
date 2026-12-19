---
title: XOR 最小値を求める整数集合
documentation_of: //datastructure/ordered_set/xor_min_set.cpp
---

## 説明
非負整数集合 $S$ に対し、要素の追加・削除と、与えた整数との XOR の最小値を求める。重複は持たない。

## できること
扱う整数 `x` は符号付き 32 ビット整数に収まるとする。

- `XorMinSet s`
  空集合を作る。$O(1)$
- `void reserve(int n)`
  `n` 要素分の領域をあらかじめ確保する。$O(n)$
- `int size() const`
  要素数を返す。$O(1)$
- `bool insert(int x)`
  `x` を追加する。既にあれば `false`、追加できたなら `true`を返す。償却 $O(1)$
- `bool erase(int x)`
  `x` を削除する。存在しなければ `false`、削除できたなら `true` を返す。$O(1)$
- `bool contains(int x) const`
  `x` が含まれるかを返す。$O(1)$
- `int xor_min(int x) const`
  $\min_{y \in S} (x \oplus y)$ を返す。空集合なら `-1`。$O(1)$

## 使い方
```cpp
XorMinSet s;
s.insert(3);
s.insert(9);
int a = s.xor_min(10);  // 3
s.erase(9);
int b = s.xor_min(10);  // 9
```

## 実装上の補足
16 分木の圧縮トライで実装している。削除した節は再利用するため、使用領域はこれまでの最大要素数に対して線形に収まる。
