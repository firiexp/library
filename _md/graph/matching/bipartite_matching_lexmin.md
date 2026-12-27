---
title: 辞書順最小二部マッチング(Lexicographically Minimum Bipartite Matching)
documentation_of: //graph/matching/bipartite_matching_lexmin.cpp
---

## 説明
二部グラフの最大マッチングのうち、左頂点の番号順に並べた対応先の列が辞書順最小になるものを求める。
未マッチを `-1` とし、右頂点番号 `0, 1, ...` より小さいものとして比較する。

## できること
左頂点数を $L$、右頂点数を $R$、辺数を $M$ とする。頂点数の和、$L+1$、辺数は `int` に収まる必要がある。使用領域は $O(L+R+M)$。

- `BipartiteMatchingLexMin bm(l, r)`
  左 `l` 頂点、右 `r` 頂点の二部グラフを作る。`l` と `r` は非負とする。$O(L+R)$
- `void add_edge(int a, int b)`
  左 `a` と右 `b` の間に辺を張る。$0 \le a < L$、$0 \le b < R$ とする。多重辺も扱える。償却 $O(1)$
- `int max_matching()`
  辞書順最小の最大マッチングを構成し、辺数を返す。$O(LM+L+R)$。前回の呼び出し後に辺を追加していなければ $O(L)$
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

## 実装上の補足
Hopcroft-Karp 法で最大マッチングを求め、左頂点の番号順に対応先を確定する。
左頂点 $i$ の対応先から交互道を逆向きにたどり、番号が $i$ より大きい未マッチの左頂点に届けば、対応を入れ替えて $i$ を未マッチにする。
届かなければ、必要に応じて未マッチの右頂点からも探索し、最大マッチングのまま $i$ に割り当てられる右頂点のうち番号が最小のものを選ぶ。

右頂点から左頂点をたどる隣接表は 1 回だけ作る。各左頂点を最後に訪れたときの $i$ を記録し、同じ $i$ の探索で同じ隣接列を何度も走査するのを防ぐ。
