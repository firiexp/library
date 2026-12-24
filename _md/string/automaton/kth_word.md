---
title: 有限オートマトンの辞書順k番目の文字列
documentation_of: //string/automaton/kth_word.cpp
---

## 説明
`DFA<W>` が受理する長さ $n$ の文字列から、辞書順で $k$ 番目を復元する。

## できること
状態数を $S$、復元する文字列の長さを $n$、文字種数を $W$ とする。順位は 0 始まりで、`ULLONG_MAX` まで指定できる。
受理語数は `kth_word` では $k+1$、`DFAKthWord` では `max_rank` より 1 大きい値で打ち切り、長さごとに並べた受理語数の組の種類数を $D$ とする。

- `optional<vector<int>> kth_word(a, n, k)`
  長さ `n` の受理語のうち `k` 番目の文字番号列を返す。存在しなければ `nullopt`。時間 $O(DSW + nW)$、領域 $O(DS)$
- `optional<string> kth_word(a, n, k, alphabet)`
  同じ受理語の文字番号 `c` を `alphabet[c]` に置き換えて返す。時間 $O(DSW + nW)$、領域 $O(DS)$
- `DFAKthWord index(a, max_length, max_rank = ULLONG_MAX)`
  長さ 0 から `max_length` まで、各状態からの受理語数を前計算する。時間 $O(DSW)$、領域 $O(S(D+W))$
- `index.kth(n, k)`、`index.kth(n, k, alphabet)`
  前計算を使い、`kth_word` と同じ文字番号列または文字列を返す。`0 <= n <= max_length`、`k <= max_rank` とする。時間 $O(nW)$

## 使い方
`alphabet` は長さ $W$ の `string_view` で、並べた順が辞書順になる。
個数だけを求める場合は `count_words` を使う。
禁止語の例には `string/automaton/avoid_patterns.cpp` も include する。

```cpp
auto a = avoid_patterns<2, 'a'>({"aa"});
auto word = kth_word(a, 3, 1, "ab");
DFAKthWord index(a, 100, 1000);
auto first = index.kth(3, 0);
auto second = index.kth(3, 1, "ab");
```

この例では `word` と `second` は `"abb"`、`first` は `{0, 1, 0}` になる。

## 実装上の補足
受理語数を `unsigned long long` で保持し、`ULLONG_MAX` を超えたかどうかをビット列に記録する。
受理語数の組に周期が見つかれば、復元時に同じ表を繰り返し参照する。
