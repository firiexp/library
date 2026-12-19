---
title: ワイルドカード付きパターン照合
documentation_of: //string/pattern_matching/wildcard_pattern_matching.cpp
---

## 説明
ワイルドカードを含む文字列とパターンについて、一致する開始位置をすべて求める。
ワイルドカードは任意の 1 文字に一致する。

## できること
`text` の長さを $N$、`pattern` の長さを $M$ とする。

- `vector<int> wildcard_pattern_matching(const string& text, const string& pattern, char wildcard = '*')`
  開始位置 $0, 1, \ldots, N - M$ の順に、一致なら $1$、不一致なら $0$ を並べた配列を返す。$M = 0$ なら全 $N + 1$ 箇所で $1$ を返す。$O(N\log N)$

## 使い方
任意のバイト列を扱えるが、`wildcard` に指定した文字は通常文字として使えない。

```cpp
auto matches = wildcard_pattern_matching("ab*aba", "a*"); // {1, 0, 1, 1, 0}
```

## 実装上の補足
両方が通常文字の位置でのバイト値差の二乗和を NTT で畳み込み、$0$ かどうかで一致を判定する。
必要に応じて 2 つの素数 mod（$998244353, 1004535809$）で照合するため、剰余の衝突による誤一致は起きない。
