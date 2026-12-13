---
title: 区間内の最長回文の長さ
documentation_of: //string/palindrome/longest_palindrome_query.cpp
---

## 説明
文字列の指定区間に収まる最長の回文部分文字列の長さを求める。

## できること
文字列 `s` の長さを $N$ とする。

- `LongestPalindromeQuery q(const string &s)`
  文字列 `s` に対して前処理をする。時間・領域 $O(N\log N)$
- `int query(int l, int r) const`
  半開区間 $[l, r)$ に収まる最長の回文の長さを返す。$O(\log N)$

## 使い方
```cpp
LongestPalindromeQuery q("abccba");
int whole = q.query(0, 6); // 6
int inner = q.query(1, 5); // 4
int left = q.query(0, 4);  // 2
```

## 実装上の補足
Manacher 法で求めた奇数長・偶数長の回文半径に Sparse Table を構築し、クエリごとに最大の半径を二分探索する。
