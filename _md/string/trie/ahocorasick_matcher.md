---
title: 文字列のパターン一致位置列挙
documentation_of: //string/trie/ahocorasick_matcher.cpp
---

## 説明
複数のパターンがテキストに現れる位置を Aho-Corasick 法で列挙する。
重なる出現も数え、同じ文字列を複数登録した場合は入力順の添字 `id` で区別する。

## できること
パターンの総長を $P$、パターン数を $K$、状態数を $V$、文字種数を $W$ とする。

- `AhoCorasickMatcher<W, start>(const vector<string>& patterns)`
  パターン配列から構築する。時間 $O(P+K+WV)$、領域 $O(WV+K)$
- `void scan(string_view chunk, f)`
  前回の続きから `chunk` を検索し、一致ごとに `f(int id, long long position)` を呼ぶ。`position` はつなげたテキストでの0始まりの出現開始位置。入力長を $N$、一致数を $Z$、関数 `f` の1回の計算量を $F$ として、時間 $O(1+N+ZF)$、追加領域 $O(1)$
- `void reset()`
  次の `scan` から別のテキストを先頭位置0で検索する。$O(1)$

## 使い方
`0 <= start`、`1 <= W <= 256 - start` とする。
パターンとテキストの各文字 `c` は `unsigned char` として `start <= c < start + W` を満たす必要がある。
空パターンは各文字の直前とテキスト末尾に一致する。例えば `"ab"` では位置0・1・2で `f` を呼ぶ。

`"ab"` と `"aba"` を順に渡すと、`"ababa"` を検索した場合と同じ結果になる。

```cpp
AhoCorasickMatcher<26, 'a'> matcher({"aba", "ba", "aba"});
vector<pair<int, long long>> matches;
auto emit = [&](int id, long long position) {
    matches.emplace_back(id, position);
};
matcher.scan("ab", emit);
matcher.scan("aba", emit); // matches = { {0, 0}, {2, 0}, {1, 1}, {0, 2}, {2, 2}, {1, 3} }
```

`scan` は一致の終端位置が小さい順に `f` を呼ぶ。同じ終端では長いパターンから順に、同一文字列では `id` の昇順に呼ぶ。
パターンを変更するときは照合器を作り直す。
`f` の実行中は同じ照合器の `scan` や `reset` を呼んだり、照合器自体を変更したりしてはならない。

## 実装上の補足
各状態に、failure link をたどって最初にパターンの終端となる状態へのリンクを持つ。
`scan` はこのリンクを使い、一致する接尾辞だけを列挙する。
