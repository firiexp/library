---
title: 回文判定
documentation_of: //string/palindrome/is_palindrome.cpp
---

## 説明
文字列や配列が回文かを判定する。

## できること
列 `s` の長さを $N$ とする。

- `bool is_palindrome(string_view s)`：`'?'` も通常の文字として比較し、`s` が回文なら `true` を返す。$O(N)$
- `bool is_palindrome(const vector<T>& s)`：要素を `==` で比較し、`s` が回文なら `true` を返す。$O(N)$
- `bool is_palindrome(string_view s, char wildcard)`：`s` に含まれる `wildcard` をそれぞれ任意の文字に置き換えて回文にできるなら `true` を返す。$O(N)$

## 使い方
```cpp
#include <bits/stdc++.h>
#include "string/palindrome/is_palindrome.cpp"

int main() {
    std::string_view s = "ab?a";
    assert(!is_palindrome(s));
    assert(is_palindrome(s, '?'));

    std::vector<int> a = {1, 2, 1};
    assert(is_palindrome(a));
}
```
