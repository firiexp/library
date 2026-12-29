---
title: Trie 木
documentation_of: //string/trie/trie.cpp
---

## 説明
文字列を共通の接頭辞ごとにまとめ、登録した単語の ID や、指定した接頭辞を持つ単語の範囲を求める。
単語をまとめて登録し、接頭辞に対応する区間だけを調べる場合は [基数木](radix_trie.cpp.html) も使える。

## できること
文字種数を $W$、根を含むノード数を $V$、重複を含む登録単語数を $K$ とする。
$W$ は正とし、$V, K$ はそれぞれ `int` に収まる必要がある。
文字変換は $O(1)$ とする。木全体の使用領域は $O(V + K)$。

- `Trie<W, start> trie`
  `start` から始まる連続した $W$ 種類の文字を扱う。既定の `Trie<>` は英小文字用の `Trie<26, 'a'>`。$O(1)$
- `MappedTrie<W, F> trie(f)`
  各文字を $[0, W)$ の整数に写す関数 `f` を使う。同じ番号に写る文字は区別しない。$O(1)$
- `int add(string_view s, int x)`
  文字列 `s` を ID `x` で登録し、終端ノード番号を返す。償却 $O(|s|)$
- `int find(string_view s) const`
  根から `s` をたどったノード番号を返す。単語の途中でもよい。経路がなければ `-1`。$O(|s|)$
- `int find(int cur, char c) const`
  ノード `cur`（`cur >= 0`）から文字 `c` で遷移した先を返す。なければ `-1`。$O(1)$
- `int id(int cur) const`
  ノード `cur` に最後に登録した ID を返す。未登録や `cur < 0` では `-1`。$O(1)$
- `vector<int> idxs(int cur) const`
  ノード `cur` に登録した ID を挿入順で返す。未登録や `cur < 0` では空。返す ID の個数を $k$ として $O(k)$
- `PrefixIntervals prefix_intervals() const`
  文字番号の辞書順に並べた ID 列 `order` と、各ノードに対応する半開区間 `range` を返す。同じ単語の ID は挿入順に並ぶ。$O(V + K)$

## 使い方
根の番号は `0` で、空文字列に対応する。
`index.range[node]` は、ノード `node` までの文字列を接頭辞に持つ全単語の ID が `index.order` に並ぶ区間を表す。

```cpp
Trie<> trie;
int terminal = trie.add("apple", 4);
trie.add("ape", 7);
trie.add("apple", 2);
int node = trie.find("app");
auto index = trie.prefix_intervals(); // index.order = {7, 4, 2}
auto [l, r] = index.range[node]; // [1, 3)
auto ids = trie.idxs(terminal); // {4, 2}
```

## 実装上の補足
子が 1 つで親子のノード番号が連続するときは、遷移先の番号を省く。
$W > 256$ では実際に使う文字番号だけを連想配列に記録する。各ノードの子の数は `char` が取れる値の個数以下になる。
