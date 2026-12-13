---
title: 辞書順で k 番目の相異なる非空部分列
documentation_of: //string/subsequence/kth_subsequence.cpp
---

## 説明
文字列の相異なる非空部分列を辞書順に並べたとき、指定した順位のものを求める。

## できること
`s` の長さを $N$、`s` に現れる文字の種類数を $\sigma$ とする。

- `string kth_subsequence(string_view s, unsigned long long k)`
  文字を符号なしバイトとして比較し、辞書順で `k` 番目（0 始まり）の非空部分列を返す。存在しなければ空文字列を返す。$O(N\sigma)$

## 使い方
`"aba"` の相異なる非空部分列は辞書順に `a, aa, ab, aba, b, ba` の 6 通り。

```cpp
auto a = kth_subsequence("aba", 1); // "aa"
auto b = kth_subsequence("aba", 6); // ""
```

## 実装上の補足
各位置の直後から始まる接尾辞について、相異なる非空部分列の個数を $k$ で打ち切って求める。復元時は `s` に現れる文字だけを辞書順に調べ、この個数を使って先頭から 1 文字ずつ決める。
