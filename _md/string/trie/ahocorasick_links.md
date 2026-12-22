---
title: Aho-Corasick 法の親と failure link
documentation_of: //string/trie/ahocorasick_links.cpp
---

## 説明
複数のパターンを Trie 木に登録し、各ノードの親と failure link を求める。
failure link は、そのノードが表す文字列の真の接尾辞のうち、Trie 木にある最長のものを指す。

## できること
パターンの総長を $P$、ノード数を $V$、文字種数を $W$ とする。

- `AhoCorasickLinks<W, start> ac`
  根だけの Trie 木を作る。$O(W)$
- `void reserve(int n)`
  根を含む `n` ノード分の領域を確保する。$W \le 16$ なら $O(Wn)$、それ以外は $O(n)$
- `int add(const string& s)`
  パターン `s` を登録し、終端ノードの番号を返す。償却 $O(W|s|)$
- `int size() const`
  根を含むノード数を返す。$O(1)$
- `void build()`
  failure link と幅優先順を求める。$W \le 16$ なら $O(WV)$、それ以外は $O(W(P+V))$
- `int parent(int x) const`
  ノード `x` の親を返す。根なら `-1`。$O(1)$
- `int fail(int x) const`
  ノード `x` の failure link の行き先を返す。根なら `-1`。$O(1)$
- `const vector<int>& order() const`
  幅優先順に並べたノード番号列を返す。$O(1)$

$W \le 16$ では全ノードの遷移表を持ち、領域は $O(WV)$。
$W > 16$ では根を除いて $R$ 行の遷移表を使う。$R$ は最大 $2\lfloor 2^{18}/W\rfloor$。
この場合、領域は構築時に $O(V+W+WR)$、構築後に $O(V+W)$。

## 使い方
`start` は最小の文字コードで、0以上255以下とする。`W` は1以上 `256 - start` 以下とする。
各文字 `c` を `unsigned char` として読み、`start <= c < start + W` を満たすものとする。

根の番号は `0` で、新しいノードには追加順に番号を付ける。
同じパターンを登録すると同じ番号を返す。空パターンの終端は根となる。
全パターンを登録してから `build()` を1回だけ呼ぶ。`fail` と `order` は構築後に使う。

```cpp
AhoCorasickLinks<26, 'a'> ac;
int v = ac.add("abc");
int w = ac.add("bc");
ac.build();
int p = ac.parent(v);
int f = ac.fail(v);
```

この例で `p` は `"ab"` のノード番号、`f` は `w` となる。

## 実装上の補足
文字種が多いときは子のリストと一部のノードの遷移表を併用する。
テキストを検索する場合は、全ノードの遷移表を持つ [AhoCorasick](ahocorasick.cpp.html) を使う。
