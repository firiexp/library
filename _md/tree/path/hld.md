---
title: HL分解(HL Decomposition)
documentation_of: //tree/path/hld.cpp
---

## 説明
根つき木を Euler Tour 順の連続区間へ写し、パスや部分木を少数個の区間に分解する。

## できること
頂点数を $N$ とする。区間を渡す API の計算量には callback の処理を含めない。
集約 API は区間集約 `q`・`ql`・`qr` が $O(\log N)$、結合演算 `f` が $O(1)$ の場合を示す。

- `HeavyLightDecomposition hld(n)`
  頂点数 `n` の木を作る。`add_edge` で辺を追加した後に `build` を呼ぶ。$O(N)$
- `HeavyLightDecomposition hld(n, edges, root = 0)`, `HeavyLightDecomposition hld(n, edges, roots)`
  頂点数 `n` と無向辺の列 `const vector<pair<int, int>>& edges` から木を作り、指定した根で前処理する。$O(N)$
- `HeavyLightDecomposition hld(g, root = 0)`, `HeavyLightDecomposition hld(g, roots)`
  隣接リスト `const vector<vector<int>>& g` から木を作り、指定した根で前処理する。$O(N)$
- `void add_edge(int u, int v)`
  異なる連結成分の頂点 `u` と `v` を辺で結ぶ。追加した辺は次の `build` で反映される。$O(1)$
- `void build(int root = 0)`
  頂点 `root` を根として木を前処理する。時間・領域 $O(N)$
- `void build(vector<int> roots)`, `void build(initializer_list<int> roots)`
  各連結成分の根を `roots` に1つずつ指定して森を前処理する。`build({v})` は `build(v)` と同じで、`build({})` は `build(0)` と同じ。時間・領域 $O(N)$
- `int head(int v) const`
  `v` を含む重いパスの先頭の頂点を返す。$O(1)$
- `int component_root(int v) const`
  `v` の連結成分の根を返す。$O(1)$
- `bool is_ancestor(int u, int v) const`
  `u` の部分木に `v` が含まれるかを返す。同じ頂点なら `true`、異なる連結成分なら `false`。$O(1)$
- `int lca(int u, int v) const`
  最近共通祖先を返す。$O(\log N)$
- `int parent(int v) const`
  親を返す。根なら `-1`。$O(1)$
- `int edge_index(int v) const`
  `v` と親を結ぶ辺の位置 `id[v]` を返す。根なら `-1`。$O(1)$
- `int edge_index(int u, int v) const`
  辺 `u - v` に対応する位置（子側の頂点の `id`）を返す。隣接しなければ `-1`。$O(1)$
- `int ancestor(int v, int k) const`
  `v` から根へ `k` 辺進んだ頂点を返す。存在しない場合は `-1`。$O(\log N)$
- `int dist(int u, int v) const`
  木上距離を返す。$O(\log N)$
- `int jump(int u, int v, int k) const`
  `u` から `v` へ `k` 辺進んだ頂点を返す。存在しない場合は `-1`。$O(\log N)$
- `pair<int, int> path_intersection(int a, int b, int c, int d) const`
  頂点パス `a -> b` と `c -> d` の共通部分を、`a -> b` の順に端点の組で返す。空、または4頂点が同じ木に属さなければ `{-1, -1}`。1頂点だけなら両端点が同じになる。$O(\log N)$
- `pair<int, int> subtree(int v, bool edge = false) const`
  部分木に対応する半開区間 `[l, r)` を返す。辺モードでは部分木の内部の辺だけを含む。$O(1)$
- `void rerooted_subtree(int v, int root, F f, bool edge = false) const`
  `root` を根とした場合の `v` の部分木に対応する空でない半開区間を、`id` の昇順で高々2回 `f(l, r)` に渡す。辺モードでは部分木の内部の辺だけを含む。$O(\log N)$
- `int rerooted_lca(int u, int v, int root) const`
  `root` を根とした場合の `u`, `v` の最近共通祖先を返す。$O(\log N)$
- `void path(int u, int v, F f, bool edge = false) const`
  パスを被覆する $O(\log N)$ 個の区間へ `f(l, r)` を呼ぶ。$O(\log N)$
- `void path_ordered(int u, int v, F f, bool edge = false) const`
  `u -> v` の順に、パスを被覆する $O(\log N)$ 個の半開区間 `[l, r)` とその向きを `f` に渡す。$O(\log N)$
- `T path_query(int u, int v, T e, Q q, F f, bool edge = false) const`
  パス上の値を `q` で集約し、`f` で結合して返す。結合は可換とする。$O(\log^2 N)$
- `T path_query_ordered(int u, int v, T e, QL ql, QR qr, F f, bool edge = false) const`
  `u -> v` の順に `ql`・`qr` の区間集約を `f` で結合して返す。$O(\log^2 N)$
- `void apply_subtree(int v, F f, bool edge = false) const`
  部分木区間へ `f(l, r)` を1回呼ぶ。$O(1)$
- `subtree_query(int v, Q q, bool edge = false) const`
  `v` の部分木クエリ。返り値の型は `q` から推論する。$O(\log N)$

## 使い方
木を構成して `build()` を呼んだあと、`id[v]` を頂点 `v` の 1 次元位置としてセグメント木や BIT に載せる。
部分木は `subtree(v)` の区間 1 本で取れる。
パスは `path` / `path_ordered` / `path_query` / `path_query_ordered` を使う。
`lca`・`dist` およびパス操作は両端点が同じ連結成分に属することを前提とする。
辺を扱うときは末尾に `true`（`edge = true`）を渡す。辺の値は `edge_index(u, v)` の位置に置く。
集約の `e` は単位元、`f(a, b)` は結合演算とする。辺のないパスの集約値は `e`。
`q(l, r)` と `ql(l, r)` は区間 `[l, r)` を添字の昇順、`qr(l, r)` は降順に集約する。

`path_ordered` の `f` は `int l, int r, bool reversed` を引数に取る関数として定義する。
`reversed` は HLD が区間ごとに決めて第3引数に渡す値で、`true` なら `r-1 -> l`、`false` なら `l -> r-1` の順に進む。

`rerooted_subtree` と `rerooted_lca` はクエリごとに根を指定できる。
前処理時の根や `id` は変更されない。引数の頂点は同じ連結成分に属することを前提とする。

次は区間和を返す `seg.query(l, r)` と組み合わせる例。

```cpp
HeavyLightDecomposition hld(n);
hld.add_edge(u, v);
hld.build();

auto [l, r] = hld.subtree(v);
auto sub = seg.query(l, r);

auto ans = hld.path_query(a, b, 0LL,
    [&](int l, int r) { return seg.query(l, r); },
    [](long long x, long long y) { return x + y; });
```

`path_ordered` で先頭から等差数列を加算する例を示す。`values` は `id` 順に並べる。

```cpp
long long offset = 0;
hld.path_ordered(u, v, [&](int l, int r, bool reversed) {
    for (int i = l; i < r; ++i) {
        long long k = offset + (reversed ? r - 1 - i : i - l);
        values[i] += first + step * k;
    }
    offset += r - l;
});
```

文字列結合も同様に、区間を指定された向きに読み、callback の呼び出し順に連結する。

2本のパスの共通部分も既存のパス API に渡せる。
共通する**頂点集合**を扱う。
端点だけの接触も1頂点のパスとして返る。

```cpp
auto [x, y] = hld.path_intersection(a, b, c, d);
if (x != -1) {
    hld.path(x, y, [&](int l, int r) { seg.apply(l, r, value); });
}
```

辺クエリや非可換パス集約などの連携例は[HL分解とセグメント木の連携レシピ](../../guides/hld_recipes.html)を参照。

## 実装上の補足
構築中は `chain` の領域に追加した辺を記録し、隣接リストの構築後に同じ領域を幅優先探索のキューに使う。
幅優先探索で各頂点の子を連続して並べ、部分木の頂点数が最大の子を先頭に移す。
最大の子が複数あれば、隣接リストで最初に現れる子を選ぶ。
先頭の子へ進む辺を重い辺とし、重い辺をたどってできるパスごとに連続した `id` を割り当てる。
このとき、`id_inv` の先頭から頂点を書き込み、末尾からは訪問を待つ頂点をスタックに積む。

位置 `i = id[v]` に対し、`chain[i].first` は `head(v)` の位置、`chain[i].up` はその親の位置を表す。親がなければ `up` は `-1`。
パスを分解するときは、`up` をたどって1つ上の重いパスに移る。
`path_ordered` は後半の区間を固定長配列に積むため動的確保を行わない。
