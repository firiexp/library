---
title: 回数上限付き編集距離
documentation_of: //string/subsequence/bounded_edit_distance.cpp
---

## 説明
2 つの文字列の編集距離を、編集回数に上限を設けて求める。
1 文字の挿入・削除・置換をそれぞれ 1 回と数える。

## できること
2 つの文字列の長さを $N, M$、上限を $K$ とする。

- `int bounded_edit_distance(string_view a, string_view b, int k)`
  `a` を `b` に変える最小の編集回数を返す。`k` を超える場合は `-1` を返す。時間 $O(K\min(N, M))$、追加領域 $O(K)$

## 使い方
```cpp
int d = bounded_edit_distance("kitten", "sitting", 3);  // 3
int e = bounded_edit_distance("kitten", "sitting", 2);  // -1
```

## 実装上の補足
長さの差が上限を超えればすぐに `-1` を返す。短い方の文字列を行に対応させ、DP 表の対角線から距離 $K$ 以内だけを 2 行分保持する。
