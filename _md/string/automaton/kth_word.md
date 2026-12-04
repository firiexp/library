---
title: 有限オートマトンの辞書順k番目の文字列
documentation_of: //string/automaton/kth_word.cpp
---

## 説明
`DFA<W>` が受理する長さ $n$ の文字列から、辞書順で $k$ 番目を復元する。

## できること
状態数を $S$、復元する文字列の長さを $n$、文字種数を $W$ とする。順位は 0 始まり。

- `optional<vector<int>> kth_word(a, n, k)`
  長さ `n` の受理語のうち `k` 番目の文字番号列を返す。存在しなければ `nullopt`。時間 $O(nSW)$、領域 $O(nS)$
- `optional<string> kth_word(a, n, k, alphabet)`
  同じ受理語の文字番号 `c` を `alphabet[c]` に置き換えて返す。時間 $O(nSW)$、領域 $O(nS)$
- `DFAKthWord index(a, max_length, max_rank = ULLONG_MAX)`
  同じ DFA で複数回復元するために、残り長さと状態ごとの受理語数を前計算する。$N$ を `max_length` として、時間 $O(NSW)$、領域 $O(NS)$
- `index.kth(n, k)`、`index.kth(n, k, alphabet)`
  前計算を使い、`kth_word` と同じ文字番号列または文字列を返す。`0 <= n <= max_length`、`k <= max_rank` とする。時間 $O(nW)$

## 使い方
`alphabet` は長さ $W$ の `string_view` で、並べた順が辞書順になる。
禁止語の例には `string/automaton/avoid_patterns.cpp` も include する。

```cpp
auto a = avoid_patterns<2, 'a'>({"aa"});
auto word = kth_word(a, 3, 1, "ab");  // "abb"
DFAKthWord index(a, 100, 1000);
auto first = index.kth(3, 0);         // {0, 1, 0}
auto second = index.kth(3, 1, "ab");  // "abb"
```

## 実装上の補足
受理語数は `__uint128_t` で保持して $k+1$（前計算では `max_rank + 1`）で飽和させるため、`ULLONG_MAX` まで順位に指定できる。
個数表は `16 * (max_length + 1) * S` バイトを使う。個数だけを求める場合は `count_words` を使う。
