---
title: 有限オートマトンの最短受理文字列
documentation_of: //string/automaton/shortest_word.cpp
---

## 説明
`DFA<W>` が受理する最短の文字列を復元する。

## できること
状態数を $S$、文字種数を $W$ とする。最短の受理語が複数あれば、文字番号の辞書順で最小のものを選ぶ。

- `optional<vector<int>> shortest_word(a)`
  最短の受理語を文字番号列で返す。空列を受理する場合は空列、受理語がなければ `nullopt`。時間 $O(SW)$、追加領域 $O(S)$
- `optional<string> shortest_word(a, alphabet)`
  同じ受理語の文字番号 `c` を `alphabet[c]` に置き換えて返す。`alphabet` は長さ $W$ の `string_view` で、並べた順が辞書順になる。時間 $O(SW)$、追加領域 $O(S)$

## 使い方
禁止語の条件には `string/automaton/avoid_patterns.cpp` を、長さの条件と合成する `intersect` には `string/automaton/dfa.cpp` を include する。

```cpp
auto avoid = avoid_patterns<2, 'a'>({"a"});
DFA<2> odd{ { {1, 1}, {0, 0}}, {false, true}, 0};
auto a = intersect(avoid, odd);
auto symbols = shortest_word(a);     // {1}
auto word = shortest_word(a, "ab");  // "b"
```

## 実装上の補足
初期状態から文字順に BFS して最短経路を復元する。
