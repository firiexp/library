---
title: 編集距離(ビット並列)
documentation_of: //string/subsequence/edit_distance.cpp
---

## 説明
2つの文字列の編集距離を求める。1文字の挿入・削除・置換をそれぞれ1回と数える。

## できること
短い方の長さを $N$、長い方の長さを $M$、ワード長を $W$ とする。

- `int edit_distance(string_view a, string_view b)`
  `a` を `b` に変える最小の編集回数を返す。時間 $O(M\lceil N/W\rceil)$、追加領域 $O(N)$

## 使い方
編集回数の上限が分からないときに使う。小さな上限 `k` 以内で変換できるかを調べるなら、`bounded_edit_distance(a, b, k)` が適している。

```cpp
int d = edit_distance("kitten", "sitting");  // 3
```

## 実装上の補足
Myers 法で DP の隣り合う値の差をビット列にまとめて更新する。
