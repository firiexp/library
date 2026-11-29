---
title: 最小全域有向木(Chu-Liu/Edmonds)
documentation_of: //graph/spanning_tree/chu_liu_edmonds.cpp
---

## 説明
指定した根から全頂点へ到達できる全域有向木のうち、辺の重みの総和が最小のものを求める。

## できること
頂点数を $N$、辺数を $M$ とする。

- `ChuLiuEdmonds<T> dmst(n, root)`
  頂点数 `n`、根 `root` の有向グラフを作る。$O(1)$
- `int add_edge(int from, int to, T cost)`
  `from` から `to` へ重み `cost` の辺を追加し、追加順に 0 から付けた辺番号を返す。負の重み、多重辺、自己ループも扱える。償却 $O(1)$
- `Result solve() const`
  最小全域有向木を求める。最悪時間 $O(N + M \log M)$、補助領域 $O(N + M)$

`Result` は次を持つ。根から到達できない頂点があれば、`exists` は `false`、`cost` は `T(0)`、`parent` と `edge_id` は空になる。

- `bool exists`
  最小全域有向木が存在するか
- `T cost`
  選んだ辺の重みの総和
- `vector<int> parent`
  `parent[v]` は頂点 `v` の親。根では `parent[root] = root`
- `vector<int> edge_id`
  `edge_id[v]` は頂点 `v` に入る採用辺の番号。根では `edge_id[root] = -1`

## 使い方
`add_edge` で全辺を追加してから `solve()` を呼び、`exists` が `true` なら親配列と辺番号を参照する。

## 実装上の補足
Skew heap + Union-Find による Chu-Liu/Edmonds 法。
