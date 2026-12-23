---
title: 部分集合と上位集合のゼータ変換・メビウス変換
documentation_of: //math/internal/bitwise_transform.cpp
---

## 説明
`or_convolution`、`and_convolution`、`subset_convolution`、集合冪級数の指数と対数が使う内部実装。
部分集合または上位集合の総和を求めるゼータ変換と、その逆のメビウス変換を扱う。

## 実装上の補足
固定 mod の変換には AVX2 を使える。先頭の 3 段を 8 要素ずつまとめて計算する。
