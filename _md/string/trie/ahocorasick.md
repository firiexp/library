---
title: Aho-Corasick法
documentation_of: //string/trie/ahocorasick.cpp
---

## 説明
複数のパターンを Trie 木に登録し、テキスト中の出現回数を求める。
親と failure link だけを求める場合は [AhoCorasickLinks](ahocorasick_links.cpp.html) を使える。

## できること
ノード数を $V$、文字種数を $W$、全ての文字への遷移を表で持つノード数を $R$ とする。

- `AhoCorasick<W, start> ac`
  根だけの Trie 木を作る。$O(W)$
- `int add(const string& s, int cur = 0)`
  ノード `cur` から文字列 `s` を登録し、終端ノードの番号を返す。新しいノードが $k$ 個なら償却 $O(|s|+Wk)$
- `void build()`
  failure link と検索用の遷移を構築する。時間 $O(WV)$、領域 $O(V+WR)$
- `int next(int x, char c) const`
  ノード `x` で文字 `c` を読んだときの遷移先を返す。$O(1)$
- `vector<long long> occurrence_counts(const string& text) const`
  各ノードが表す文字列の出現回数をノード番号順に返す。重なりも数える。時間 $O(|text|+V)$、追加領域 $O(V)$

## 使い方
`start` に最小の文字コードを指定する。`0 <= start`、`1 <= W <= 256 - start` とする。
パターンとテキストの各文字 `c` は `unsigned char` として `start <= c < start + W` を満たす必要がある。

全パターンを登録してから `build()` を1回呼び、`next` や `occurrence_counts` で検索する。
同じパターンの終端は同じノードになる。空パターンの終端は根の `0` で、出現回数は `text.size()+1` となる。

```cpp
AhoCorasick<26, 'a'> ac;
int ab = ac.add("ab");
int bc = ac.add("bc");
ac.build();
auto counts = ac.occurrence_counts("abcbc");
long long ans = counts[ab] + counts[bc]; // 3
```

`ac.ord` は幅優先順のノード番号列、`ac.v[x].fail` は failure link の行き先で、根では `-1` となる。
`ac.v[x].val` は利用者が値を記録できる `int` 型の変数で、初期値は `0`。

## 実装上の補足
子の少ないノードでは文字と遷移先だけを記録し、必要なときに failure link をたどる。
リンクをたどる回数が一定以下になるように、一部のノードには全ての文字への遷移表を持たせる。
