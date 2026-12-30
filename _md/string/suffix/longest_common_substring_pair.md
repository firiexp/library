---
title: 2文字列の最長共通部分文字列
documentation_of: //string/suffix/longest_common_substring_pair.cpp
---

## 説明
2つの文字列に共通する最長の連続部分文字列を求め、両方の文字列での位置を返す。

## できること
文字列 `s` と `t` の長さをそれぞれ $N, M$ とする。$N + M$ は `int` の最大値未満とする。

- `SubstringMatch longest_common_substring(string_view s, string_view t)`
  `s` 上の半開区間 `[s_l, s_r)` と `t` 上の半開区間 `[t_l, t_r)` を返す。最長解が複数なら任意の1組を返す。共通の文字がなければ `{0, 0, 0, 0}` を返す。時間 $O(N+M)$、追加領域 $O(\min(N,M))$

## 使い方
文字列の組ごとに1回だけ検索するときに使う。片方を固定して繰り返し検索する場合は `suffix_automaton.cpp` の `SuffixAutomaton` を使うと、最初に作った索引を再利用できる。

既定ではすべての文字を扱える。文字種を限定するときは `longest_common_substring<W, start>(s, t)` と書く（英小文字のみなら `<26>`）。
$1 \le W \le 256$ とし、各文字は `start` から連続する $W$ 種類に収まるものとする（$W < 256$ のとき `start` の既定値は `'a'`）。

```cpp
string s = "banana", t = "ananas";
auto match = longest_common_substring(s, t);
string part = s.substr(match.s_l, match.s_r - match.s_l); // "anana"
```

## 実装上の補足
短い方の文字列から一定間隔で部分文字列を取り出し、ハッシュ値を使って一致する候補を探す。候補は元の文字列どうしを比較して確かめる。
照合回数が上限を超えた場合や、得られた一致が短くて最長と確定できない場合は、接尾辞配列を使う。このときは長い方の文字列を重なりのある区間に分け、区間ごとに調べる。
