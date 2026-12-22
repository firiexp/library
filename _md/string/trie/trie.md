---
title: Trie 木
documentation_of: //string/trie/trie.cpp
---

## 説明
文字列を共通の prefix ごとにまとめ、登録した単語の ID や、指定した prefix を持つ単語の範囲を求める。
単語をまとめて登録し、prefix に対応する区間だけを調べる場合は [基数木](radix_trie.cpp.html) も使える。

## できること
文字種数を $W$、文字変換を $O(1)$ とする。

- `Trie<W, start> trie`
  `start` から始まる連続した $W$ 種類の文字を扱う。`Trie<>` は英小文字用の `Trie<26, 'a'>`。$O(W)$
- `MappedTrie<W, F> trie(f)`
  文字を $[0, W)$ の整数に写す関数 `f` を使う。$O(W)$
- `int add(string_view s, int x)`
  文字列 `s` を ID `x` で登録し、終端ノード番号を返す。償却 $O(W|s|)$
- `int find(string_view s) const`
  根から `s` をたどったノード番号を返す。単語の途中でもよい。経路がなければ `-1`。$O(|s|)$
- `int find(int cur, char c) const`
  ノード `cur`（`cur >= 0`）から文字 `c` で遷移した先を返す。なければ `-1`。$O(1)$
- `int id(int cur) const`
  ノード `cur` に最後に登録した ID を返す。未登録や `cur < 0` では `-1`。$O(1)$
- `vector<int> idxs(int cur) const`
  ノード `cur` に登録した ID を挿入順で返す。未登録や `cur < 0` では空。登録 ID の個数を $k$ として $O(k)$
- `PrefixIntervals prefix_intervals() const`
  単語 ID の列 `order` と、各ノードに対応する半開区間 `range` を返す。ノード数を $V$、登録した単語数を $K$ として、$W \le 64$ なら $O(V + K)$、$W > 64$ なら $O(WV + K)$

## 使い方
```cpp
Trie<> trie;
int terminal = trie.add("apple", 0);
int node = trie.find("app");
auto index = trie.prefix_intervals();
auto [l, r] = index.range[node];
auto ids = trie.idxs(terminal);
```

`index.order` の区間 `[l, r)` には、`"app"` を prefix に持つ登録単語の ID が並ぶ。
`order` は文字番号の辞書順で、同じ終端の ID は挿入順を保つ。
