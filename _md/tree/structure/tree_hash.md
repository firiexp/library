---
title: 木ハッシュ(Tree Hash)
documentation_of: //tree/structure/tree_hash.cpp
---

## 説明
根付き木の各頂点に、部分木の同型類を表す 0 始まりの id を割り当てる。
同じ呼び出しで得た `id[u]` と `id[v]` が等しいとき、かつそのときに限り、頂点 `u` と `v` の部分木は同型となる。

## できること
頂点数を $N$ とする。

- `static pair<int, vector<int>> TreeHash::classify(int n, const vector<pair<int, int>>& edges, int root = 0)`
  無向辺の列 `edges` で表した `n` 頂点の木を `root` で根付け、`{同型類の個数, 各頂点の id}` を返す。$O(N)$
- `static pair<int, vector<int>> TreeHash::classify(const vector<int>& parent)`
  親配列から `{同型類の個数, 各頂点の id}` を返す。根 `r` は `parent[r] == r` とする。$O(N)$
- `TreeHash th(n)`
  `n` 頂点の木を作る。$O(N)$
- `void add_edge(int u, int v)`
  無向辺を追加する。償却 $O(1)$
- `vector<int> build(int root = 0)`
  `root` を根として各頂点の id を求めて返す。$O(N)$
- `int th[v]`
  `build` で求めた頂点 `v` の id を返す。$O(1)$
- `int kinds() const`
  `build` で求めた同型類の個数を返す。$O(1)$

## 使い方
無向辺の順序と各辺の端点の順序は任意で、親配列を用意する必要はない。

```cpp
vector<pair<int, int>> edges = { {3, 4}, {2, 1}, {0, 3}, {1, 0} };
auto [kinds, id] = TreeHash::classify(5, edges, 0);  // kinds = 3, id[1] == id[3]
```

親配列が分かっている場合は `TreeHash::classify` を使う。頂点番号と親子関係の大小は問わない。

```cpp
vector<int> parent = {2, 2, 2};
auto [kinds, id] = TreeHash::classify(parent);  // kinds = 2, id[0] == id[1]
```

辺を 1 本ずつ読み込むときは、辺をすべて追加してから `build(root)` を呼ぶ。

```cpp
TreeHash th(5);
for (auto [u, v] : edges) th.add_edge(u, v);
auto id = th.build(0);
```

異なる 2 つの木の比較や頂点対応の復元には `tree/structure/tree_isomorphism.cpp` の `tree_isomorphism` または `rooted_tree_isomorphism` を使う。

## 実装上の補足
葉を同じ同型類とし、高さの低い順に子の同型類とその個数で親を分類する。
辺の列を受け取る `classify` は、根以外の各頂点について、未処理の隣接頂点の番号の XOR を求める。
子をすべて処理すると親の番号だけが残るため、隣接リストの構築と根からの探索を省ける。
