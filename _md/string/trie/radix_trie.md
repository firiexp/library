---
title: 基数木による接頭辞検索
documentation_of: //string/trie/radix_trie.cpp
---

## 説明
単語を辞書順に並べ、指定した prefix を持つ単語の範囲を求める。
単語は構築時にまとめて登録する。後から単語を追加する場合は [Trie 木](trie.cpp.html) を使う。

## できること
単語数を $N$、単語の長さの総和を $L$、文字種数を $W$ とする。
単語に現れる文字の種類数の上限を $A$ とし、$1 \le A \le W$ とする。

- `RadixTrie<W, start> trie(words)`
  `start` から始まる連続した $W$ 種類の文字をバイト値の順に扱う。`RadixTrie<>` は英小文字用。時間・領域とも $O(W + L + A N)$
- `vector<int> order`
  `words` の添字を単語の辞書順に並べた列。同じ単語の添字は入力順に並ぶ。
- `pair<int, int> range(string_view s) const`
  `s` を prefix に持つ単語に対応する `order` の半開区間を返す。該当する単語がなければ `{0, 0}`。$O(|s|)$

## 使い方
`words` には各要素を $O(1)$ で `string_view` に暗黙変換できる `vector` を渡す。
構築後に `words` を変更しても検索結果は変わらない。
登録する単語と検索する prefix には、指定した範囲の文字だけを使う。

```cpp
vector<string> words = {"apple", "banana", "app", "apple"};
RadixTrie<> trie(words);
auto [l, r] = trie.range("app");
```

`order` は `{2, 0, 3, 1}` で、`[l, r)` は $[0, 3)$ となる。

## 実装上の補足
基数木を使い、分岐のない長い経路をまとめて持つ。
`start` のバイト値を $b$ として、$1 \le W \le 256 - b$ とする。
遷移表の要素数と圧縮した経路に含まれる文字の総数は、それぞれ `int` に収める。
