---
title: 回数上限付き編集距離
documentation_of: //string/subsequence/bounded_edit_distance.cpp
---

## 説明
2 つの文字列の編集距離を、編集回数に上限を設けて求める。
1 バイトの挿入・削除・置換をそれぞれ 1 回と数える。

## できること
短い方の長さを $N$、長い方の長さを $M$、上限を $K$（$K \ge 0$）とする。

- `int bounded_edit_distance(string_view a, string_view b, int k)`
  `a` を `b` に変える最小の編集回数を返す。`k` を超える場合は `-1` を返す。時間 $O(N+M+K^2)$、追加領域 $O(K)$

## 使い方
```cpp
int d = bounded_edit_distance("kitten", "sitting", 3);  // 3
int e = bounded_edit_distance("kitten", "sitting", 2);  // -1
```

## 実装上の補足
$M-N>K$ なら直ちに `-1` を返し、$\lceil NM/64\rceil \le K^2$ のときはビット並列の `edit_distance` に切り替える。
それ以外では短い方を区間に分け、対角線ごとの最遠到達位置を編集回数順に更新する。
一致長の直接走査が増えた区間だけ `SuffixArrayQuery` を遅延構築して $O(1)$ で読み飛ばす。
