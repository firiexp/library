---
title: 辞書順で k 番目の相異なる非空部分列
documentation_of: //string/subsequence/kth_subsequence.cpp
---

## 説明
文字列の相異なる非空部分列を辞書順に並べたとき、指定した順位のものを求める。

## できること
`s` の長さを $N$ とする。

- `string kth_subsequence(string_view s, unsigned long long k)`
  文字を符号なしバイトとして比較し、辞書順で `k` 番目（0 始まり）の非空部分列を返す。存在しなければ空文字列を返す。時間 $O(N)$、返り値を除く領域 $O(1)$

## 使い方
`"aba"` の相異なる非空部分列は辞書順に `a, aa, ab, aba, b, ba` の 6 通り。

```cpp
auto a = kth_subsequence("aba", 1);
auto b = kth_subsequence("aba", 6);
```

`a` は `"aa"`、`b` は空文字列となる。

## 実装上の補足
先頭の文字ごとに部分列の個数を数える。同じ文字が連続する区間は、1 文字加えるごとの増加数が一定なのでまとめて扱う。
末尾から数えた個数の合計が `k` を超えたら、残りの接頭辞を右から走査し、それまでの最小値以下の文字だけを復元の候補にする。
