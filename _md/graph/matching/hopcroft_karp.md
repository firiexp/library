---
title: Hopcroft-Karp法
documentation_of: //graph/matching/hopcroft_karp.cpp
---

## 説明
二部グラフの最大マッチングを Hopcroft-Karp 法で求める。

## できること
左頂点数を $L$、右頂点数を $R$、辺数を $M$ とする。

- `HopcroftKarp hk(l, r)`
  左 `l` 頂点、右 `r` 頂点の二部グラフを作る。$O(L+R)$
- `void add_edge(int a, int b)`
  左 `a` と右 `b` の間に辺を追加する。償却 $O(1)$
- `int max_matching()`
  最大マッチングを求め、その辺数を返す。$O((L+R+M)\sqrt{L+R})$
- `vector<int> match_left`
  各左頂点に対応する右頂点番号。未マッチなら `-1`。
- `vector<int> match_right`
  各右頂点に対応する左頂点番号。未マッチなら `-1`。
- `vector<pair<int, int>> get_pairs() const`
  マッチした辺を `(左頂点番号, 右頂点番号)` の組として左頂点番号の昇順に返す。$O(L)$
- `pair<vector<int>, vector<int>> minimum_vertex_cover()`
  最小頂点被覆を `(左頂点列, 右頂点列)` で返す。未計算なら内部で `max_matching()` を呼ぶ。計算済みなら $O(L+R+M)$

## 使い方
辺をすべて追加してから `max_matching()` を呼ぶ。
辺追加後に再度呼ぶと、既存のマッチングから最大マッチングへ更新する。
辞書順最小のマッチングが必要なときは `BipartiteMatchingLexMin` を使う。

## 実装上の補足
マッチングが空のときは、左頂点の番号順に空いている隣接右頂点と組にする。その後は BFS で最短の増加路の長さを求め、DFS でその長さの増加路を探す。
