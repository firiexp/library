---
title: 接頭辞と部分文字列の最長共通部分列
documentation_of: //string/subsequence/prefix_substring_lcs.cpp
---

## 説明
固定した文字列 $S, T$ について、$S$ の接頭辞と $T$ の部分文字列の最長共通部分列（LCS）の長さを求める。

## できること
$M$ を $S$ の長さ、$N$ を $T$ の長さとする。

- `PrefixSubstringLCS lcs(S, T)`
  文字列 `S`, `T` からクエリ用の表を作る。時間・領域ともに $O(MN)$
- `int query(int a, int b, int c) const`
  $S[0,a)$ と $T[b,c)$ の LCS の長さを返す。添字は 0 始まりで、$0 \le a \le M$、$0 \le b \le c \le N$ とする。$O(\log N)$

## 使い方
```cpp
PrefixSubstringLCS lcs("abac", "cabca");
int x = lcs.query(3, 1, 5);  // "aba" と "abca" の LCS 長は 3
int y = lcs.query(2, 2, 4);  // "ab" と "bc" の LCS 長は 1
```

## 実装上の補足
Seaweed 法で $S$ を 1 文字ずつ読み、$T[b,c)$ の右端 $c$ ごとに、LCS の長さが 1 増える左端 $b$ の上限を記録する。
$\Theta(\log N)$ 行ごとに Wavelet Matrix を $O(N\log N)$ 時間で構築する。クエリでは直前の Wavelet Matrix で求めた長さに、残りの行で伸びた分を足す。
