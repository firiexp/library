---
title: ワイルドカード付きパターン照合
documentation_of: //string/pattern_matching/wildcard_pattern_matching.cpp
---

## 説明
ワイルドカードを含む文字列とパターンについて、一致する開始位置をすべて求める。
ワイルドカードは任意の 1 文字に一致する。

## できること
`text` の長さを $N$、`pattern` の長さを $M$ とする。$N \le 2^{21}$ を満たすこと。

- `vector<int> wildcard_pattern_matching(const string& text, const string& pattern, char wildcard = '*')`
  開始位置 $0, 1, \ldots, N - M$ の順に、一致なら $1$、不一致なら $0$ を並べた配列を返す。$M > N$ なら空配列、$M = 0$ なら $1$ を $N + 1$ 個並べた配列を返す。時間 $O(N\log N)$、領域 $O(N)$

## 使い方
任意のバイト列を扱えるが、`wildcard` に指定した文字は通常文字として使えない。

```cpp
auto matches = wildcard_pattern_matching("ab*aba", "a*"); // {1, 0, 1, 1, 0}
```

## 実装上の補足
短い周期や文字の出現位置を使って一致する位置を絞り込む。
候補が多い場合は、通常文字どうしの差の二乗和を NTT で求める。必要に応じて 2 つの素数 mod を使い、剰余の衝突による誤一致を防ぐ。
