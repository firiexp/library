---
title: Aho-Corasick 法の親と failure link
documentation_of: //string/trie/ahocorasick_links.cpp
---

## 説明
複数のパターンを Trie 木に登録し、各ノードの親と failure link を求める。
failure link は、そのノードが表す文字列の真の接尾辞のうち、Trie 木にある最長のものを指す。

## できること
パターンの総長を $P$、ノード数を $V$、文字種数を $W$、全ての文字への遷移表を持つノード数を $R$ とする。

- `AhoCorasickLinks<W, start> ac`
  根だけの Trie 木を作る。$O(W)$
- `void reserve(int n)`
  根を含む `n` ノード分の領域を確保する。$O(n)$
- `int add(const string& s)`
  パターン `s` を登録し、終端ノードの番号を返す。新しいノードが $k$ 個なら償却 $O(|s|+Wk)$
- `int size() const`
  根を含むノード数を返す。$O(1)$
- `void build()`
  failure link と幅優先順を求める。時間 $O(P+WV)$、領域は構築時に $O(V+WR)$、構築後に $O(V)$
- `int parent(int x) const`
  ノード `x` の親を返す。根なら `-1`。$O(1)$
- `int fail(int x) const`
  ノード `x` の failure link の行き先を返す。根なら `-1`。$O(1)$
- `const vector<int>& order() const`
  幅優先順に並べたノード番号列を返す。$O(1)$

## 使い方
`start` に最小の文字コードを指定する。`0 <= start`、`1 <= W <= 256 - start` とする。
各文字 `c` は `unsigned char` として `start <= c < start + W` を満たす必要がある。

根の番号は `0` で、新しいノードには追加順に番号を付ける。
同じパターンを登録すると同じ番号を返す。空パターンの終端は根となる。
全パターンを登録してから `build()` を1回だけ呼ぶ。`fail` と `order` は構築後に使う。

```cpp
AhoCorasickLinks<26, 'a'> ac;
int v = ac.add("abc");
int w = ac.add("bc");
ac.build();
int p = ac.parent(v); // "ab" のノード番号
int f = ac.fail(v);   // w
```

## 実装上の補足
子の数に応じて疎な遷移と遷移表を使い分け、構築後に検索用の表を解放する。
テキストを検索する場合は [AhoCorasick](ahocorasick.cpp.html) を使う。
