---
title: Trie 木
documentation_of: //string/trie/trie.cpp
---

## 説明
文字列を共通の prefix ごとにまとめ、登録した単語の ID や、指定した prefix を持つ単語の範囲を求める。

## できること
文字種数を $W$、文字変換を $O(1)$ とする。

- `Trie<W, start> trie`
  `start` から始まる連続した $W$ 種類のバイトを扱う。`Trie<>` は英小文字用の `Trie<26, 'a'>`。$O(W)$
- `MappedTrie<W, F> trie(f)`
  文字を $[0,W)$ の整数に写す関数 `f` を使う。$O(W)$
- `int add(string_view s, int x)`
  文字列 `s` を ID `x` で登録し、終端ノード番号を返す。償却 $O(W|s|)$
- `int find(string_view s) const`
  根から `s` をたどったノード番号を返す。単語の途中でもよい。経路がなければ `-1`。$O(|s|)$
- `int find(int cur, char c) const`
  ノード `cur` から文字 `c` で遷移した先を返す。なければ `-1`。$O(1)$
- `int id(int cur) const`
  ノード `cur` に対応する終端 ID を返す。終端でなければ `-1`。$O(1)$
- `const vector<int>& idxs(int cur) const`
  ノード `cur` に登録された ID 一覧を挿入順で返す。未登録や `cur < 0` では空。$O(1)$
- `PrefixIntervals prefix_intervals() const`
  単語 ID の列 `order` と、各ノードに対応する半開区間 `range` を返す。ノード数を $V$、登録した単語数を $K$ として $O(WV+K)$

## 使い方
連続した文字種なら `Trie<W, start>`、任意の文字変換を使うなら `MappedTrie<W, F>` を使う。

```cpp
Trie<> trie;
trie.add("apple", 0);
int node = trie.find("app");
auto index = trie.prefix_intervals();
auto [l, r] = index.range[node];
```

`index.order[l..r)` は、`"app"` を prefix に持つ登録単語の ID 列となる。
`order` は文字番号の辞書順で並び、同じ終端の ID は挿入順を保つ。
単語を追加した後は `prefix_intervals()` を呼び直す。

同じ単語に登録した ID だけを列挙する場合は `idxs` を使う。

```cpp
int terminal = trie.add("apple", 1);
for (int id : trie.idxs(terminal)) {
    use(id);
}
```

## 実装上の補足
- 同じ文字列を複数回挿入すると `idxs(cur)` に ID が追加され、`id(cur)` は最後に入れた値になる
- `idxs` が返す参照は `add` で無効になることがある
- `find(cur, c)` は `cur < 0` を検査しないため、呼び出し側で確認する
