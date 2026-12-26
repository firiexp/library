---
title: 有限オートマトンの遷移表
documentation_of: //string/internal/dfa_table.cpp
---

## 説明
`count_words`、`avoid_patterns`、桁 DP などが共通で使う `DFA<W>` の定義。
`W` は文字種数で、`next[v][c]` は状態 `v` で文字番号 `c` を読んだ後の状態を表す。`-1` は拒否遷移を表す。
`initial` は初期状態で、`-1` ならすべての列を拒否する。`accept[v]` は状態 `v` が受理状態かどうかを表す。

`intersect` や `unite` で条件を合成するときは `string/automaton/dfa.cpp` を include する。
