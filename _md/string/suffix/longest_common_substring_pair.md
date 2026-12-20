---
title: 2文字列の最長共通部分文字列
documentation_of: //string/suffix/longest_common_substring_pair.cpp
---

## 説明
2つの文字列に共通する最長の連続部分文字列を求め、両方の文字列での位置を返す。

## できること
文字列 `s` と `t` の長さを $N, M$ とする。

- `longest_common_substring(string_view s, string_view t)`
  `s` 上の半開区間 `[s_l, s_r)` と `t` 上の半開区間 `[t_l, t_r)` を表す `SubstringMatch` を返す。最長解が複数なら任意の1組、共通の文字がなければ4つとも `0`。時間・追加領域 $O(N+M)$

## 使い方
文字列の組ごとに1回だけ検索するときに使う。片方を固定して繰り返し検索する場合は `SuffixAutomaton` を使うと、最初に作った索引を再利用できる。

既定ではすべての文字を扱える。文字種を限定するときは `longest_common_substring<W, start>(s, t)` と書く（英小文字のみなら `<26>`）。
$1 \le W \le 256$ とし、各文字は `start` から連続する $W$ 種類に収まるものとする（$W < 256$ のとき `start` の既定値は `'a'`）。

```cpp
string s = "banana", t = "ananas";
auto match = longest_common_substring(s, t);
string part = s.substr(match.s_l, match.s_r - match.s_l); // "anana"
```

## 実装上の補足
2つの文字列を連結した接尾辞配列と LCP 配列から求める。文字列の長さや文字種数によっては、短い方の Suffix Automaton を使う。
