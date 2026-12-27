---
title: 最長回文半径(Manacher法)
documentation_of: //string/palindrome/manacher.cpp
---

## 説明
与えられた文字列について、各位置を中心とする奇数長・偶数長回文の最大半径を求める。

## できること
文字列長を $N$ とする。$N$ は `INT_MAX` 以下とする。

- `manacher(s)` : 各文字を中心とする奇数長回文の最大半径を返す。中心自身を半径に含む。時間・領域 $O(N)$
- `PalindromeRadii(s)` : 奇数長・偶数長の両方の半径を構築する。時間・領域 $O(N)$
- `odd[i]` : `s[i]` 中心の半径。最大長は $2\,odd[i]-1$
- `even[i]` : `s[i-1]` と `s[i]` の間を中心とする半径。最大長は $2\,even[i]$。$N > 0$ なら `even[0]` は $0$
- `is_palindrome(l, r)` : $0\le l\le r\le N$ とし、半開区間 $[l,r)$ が回文かを返す。空区間は `true`。$O(1)$

## 使い方
`PalindromeRadii radii(s);` とし、`radii.is_palindrome(l, r)` で判定する。
構築後の文字列更新には対応しない。
区切り文字は不要で、NUL や任意のバイトを含む文字列にも使える。

```cpp
PalindromeRadii radii("abba");
bool ok = radii.is_palindrome(0, 4);  // true
auto odd = manacher("ababa");         // {1, 2, 3, 2, 1}
```

## 実装上の補足
内部部品 `util/internal/sse2.cpp` で `FIRIEXP_HAS_SSE2` が `1` の場合は、SSE2 で 16 個の中心の左右を比較する。半径が確定しなかった中心と、両端に近い中心は Manacher 法で処理する。
`FIRIEXP_DISABLE_SIMD` を定義すると、すべての中心を Manacher 法で処理する。
