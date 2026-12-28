---
title: Hopcroft-Karp法
documentation_of: //graph/matching/hopcroft_karp.cpp
---

## 説明
二部グラフの最大マッチングを Hopcroft-Karp 法で求める。

## できること
左頂点数を $L$、右頂点数を $R$、辺数を $M$ とする。$L, R, M$ はそれぞれ `int` に収まる必要がある。

- `HopcroftKarp hk(l, r)`
  左 `l` 頂点、右 `r` 頂点の二部グラフを作る。$O(L+R)$
- `void add_edge(int a, int b)`
  左 $0 \le a < L$ と右 $0 \le b < R$ の間に辺を追加する。多重辺を許す。償却 $O(1)$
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

```cpp
HopcroftKarp hk(3, 2);
hk.add_edge(0, 1);
hk.add_edge(2, 0);
int size = hk.max_matching();  // 2
auto pairs = hk.get_pairs();   // (0, 1), (2, 0)
```

他のマッチング・フローとの使い分けは[最短路・マッチング・フローの選び方](../../guides/shortest_path_and_matching_guide.html)を参照。

## 実装上の補足
初回は貪欲法を試し、必要に応じて次数 1 の頂点から優先してマッチングを作り直す。
辺を追加した後は、既存のマッチングを使って多始点 BFS で増加路を探す。
マッチングの大きさが上界に近いときは、未マッチの頂点から双方向に探索する。
これらの処理を $O(L + R + M)$ 時間で打ち切り、[共通の探索処理](../internal/bipartite_augment.cpp.html)で残る増加路を探す。
