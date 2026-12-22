---
title: 補助木(Aux Tree)
documentation_of: //tree/subtree/auxtree.cpp
---

## 説明
指定した頂点とそれらの LCA だけを残した補助木（Virtual Tree）を構築する。

## できること
元の木の頂点数を $N$、`make` に渡す頂点数を $K$ とする。

- `AuxTree vt(n)`
  頂点数 `n` で初期化する。`add_edge` で辺を張った後に `build` を呼ぶ。$O(N)$
- `AuxTree vt(graph, root = 0)`
  木の隣接リストから頂点 `root` を根として前処理する。$O(N)$
- `void add_edge(int u, int v)`
  最初の `build` の前に無向辺を追加する。償却 $O(1)$
- `void build(int root = 0)`
  頂点 `root` を根として前処理する。根を変えて呼び直せる。$O(N)$
- `int lca(int u, int v) const`
  最近共通祖先を返す。$O(1)$
- `int distance(int u, int v) const`
  元の木で `u` と `v` を結ぶ経路の辺数を返す。$O(1)$
- `VirtualTree make(vector<int> vertices) const`
  重複を除いて補助木を作る。空集合なら `root = -1` で、`vertices` と `parent` は空になる。入力が DFS 訪問順かその逆順なら $O(K)$。並べ替えが必要な場合は $K \le (2N-1)/512$ で $O(K\log K)$、$K > (2N-1)/512$ で $O(N+K)$

## 使い方
前処理に `LCA` を使うため、$2N-1$ が `int` に収まる必要がある。
`make` が返す `VirtualTree` は `root`・`vertices`・`parent` を持つ。
`vertices` は元の木の DFS 訪問順に並び、`parent[i]` は補助木における `vertices[i]` の親の元頂点番号（根 `vertices[0]` では `-1`）を表す。
部分木 DP は `vertices` を逆順に走査すればよい。

```cpp
vector<vector<int>> graph = { {1}, {0, 2, 3}, {1}, {1, 4}, {3} };
AuxTree vt(graph);
auto tr = vt.make({4, 2});
```

`tr.root` は 1、`tr.vertices` は `{1, 2, 4}`、`tr.parent` は `{-1, 1, 1}` になる。

## 実装上の補足
頂点数に応じて比較ソートと Euler Tour の訪問位置を記録したビット列を使い分ける。
訪問順をそろえるときは、直近の `build` で指定した根を使う。
