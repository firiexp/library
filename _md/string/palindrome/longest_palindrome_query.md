---
title: 区間内の最長回文の長さ
documentation_of: //string/palindrome/longest_palindrome_query.cpp
---

## 説明
文字列の指定区間に収まる最長の回文部分文字列の長さを求める。

## できること
文字列 `s` の長さを $N$ とする。

- `LongestPalindromeQuery q(const string &s)`
  長さが `int` に収まる文字列 `s` を前処理する。時間・領域 $O(N)$
- `int query(int l, int r) const`
  半開区間 $[l, r)$ に収まる最長の回文の長さを返す。$0 \le l \le r \le N$ とし、空区間なら $0$ を返す。$O(\log N)$

## 使い方
```cpp
LongestPalindromeQuery q("abccba");
int whole = q.query(0, 6); // 6
int inner = q.query(1, 5); // 4
int left = q.query(0, 4);  // 2
```

## 実装上の補足
Manacher 法で、各文字を中心とする奇数長回文と、隣り合う文字の間を中心とする偶数長回文の最大長を求める。
最大長をセグメント木に保存し、ブロックごとの最大値から Sparse Table を作る。
