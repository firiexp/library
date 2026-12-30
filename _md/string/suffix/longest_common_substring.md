---
title: 複数文字列の最長共通部分文字列
documentation_of: //string/suffix/longest_common_substring.cpp
---

## 説明
複数の文字列すべてに現れる最長の連続部分文字列を求める。

## できること
入力数を $K$、最短の入力の長さを $L$、入力の長さの総和を $T$ とする。文字種数 `W` は `char` の範囲で定数として扱う。

- `optional<string> longest_common_substring<W, start = 'a'>(strings)`
  `vector<string>` に含まれる文字列の最長共通部分文字列を返す。複数あれば任意の1つを返す。入力がなければ `nullopt`、共通の非空部分文字列がなければ空文字列を返す。時間 $O(K+T)$、追加領域 $O(L)$

## 使い方
各文字 `c` は `start <= c < start + W` を満たすものとする。

```cpp
vector<string> strings = {"xabcy", "zabc", "abcp"};
auto common = longest_common_substring<26>(strings);
```

この例では `*common` は `"abc"` になる。
固定した文字列との最長共通部分文字列を繰り返し求める場合は `SuffixAutomaton::longest_common_substring` で構築結果を再利用できる。

## 実装上の補足
最短の入力から Suffix Automaton を構築し、ほかの入力を `scan` で走査する。
各入力での一致長を suffix link に沿って伝播し、状態ごとにすべての入力での最小値を求める。
