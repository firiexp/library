---
title: 辞書順最小二部マッチング(Lexicographically Minimum Bipartite Matching)
documentation_of: //graph/matching/bipartite_matching_lexmin.cpp
---

## 説明
二部グラフの最大マッチングのうち、左頂点の番号順に並べた対応先の列が辞書順最小になるものを求める。
未マッチを `-1` とし、右頂点番号 `0, 1, ...` より小さいものとして比較する。

## できること
左頂点数を $L$、右頂点数を $R$、辺数を $M$ とする。

- `BipartiteMatchingLexMin bm(l, r)`
  左 `l` 頂点、右 `r` 頂点の二部グラフを作る。$O(L+R)$
- `void add_edge(int a, int b)`
  左 `a` と右 `b` の間に辺を張る。償却 $O(1)$
- `int max_matching()`
  辞書順最小の最大マッチングを構成して、そのサイズを返す。$O(L(M+L+R))$
- `vector<int> match_left`
  各左頂点に対応する右頂点番号。未マッチなら `-1`。
- `vector<int> match_right`
  各右頂点に対応する左頂点番号。未マッチなら `-1`。
- `vector<pair<int, int>> get_pairs() const`
  マッチした辺を `(左頂点番号, 右頂点番号)` の組として左頂点番号の昇順に返す。$O(L)$

## 使い方
辺を追加した後は `max_matching()` を呼び直す。マッチングの辺数が変わらなくても、対応先の列は変わることがある。

```cpp
BipartiteMatchingLexMin bm(3, 2);
bm.add_edge(0, 1);
bm.add_edge(1, 1);
bm.add_edge(2, 0);

int sz = bm.max_matching();  // 2
auto left = bm.match_left;    // {-1, 1, 0}
auto pairs = bm.get_pairs();  // {(1, 1), (2, 0)}
```
