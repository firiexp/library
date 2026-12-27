---
title: Link-Cut Tree
documentation_of: //tree/dynamic_tree/link_cut_tree.cpp
---

## 説明
動的森に対して、辺の追加・削除、根の付け替え、パス上の集約を扱う。

## できること
頂点数を $N$ とする。使用領域は $O(N)$。

- `LinkCutTree<M> lct(n)`
  頂点数 `n` の森を作り、各頂点の値を `M::e()` にする。$O(N)$
- `LinkCutTree<M> lct(values)`
  頂点値の配列 `const vector<T>& values` から森を作る。$O(N)$
- `LinkCutTree<> lct(n)`
  頂点の値とパスの集約値を保存せずに、頂点数 `n` の森を作る。$O(N)$
- `bool link(int u, int v)`
  `u` と `v` の間に辺を張る。同じ連結成分なら `false`。償却 $O(\log N)$
- `bool cut(int u, int v)`
  `u` - `v` 間の辺を削除する。存在しなければ `false`。償却 $O(\log N)$
- `void evert(int v)`
  `v` を根にする。償却 $O(\log N)$
- `bool connected(int u, int v)`
  同じ木にあるかを返す。償却 $O(\log N)$
- `int get_root(int v)`
  `v` が属する木の根を返す。償却 $O(\log N)$
- `int lca(int u, int v)`
  現在の根に対する LCA を返す。非連結なら `-1`。償却 $O(\log N)$
- `int parent(int v)`
  現在の根に対する親を返す。根なら `-1`。償却 $O(\log N)$
- `void set(int v, T x)`
  頂点 `v` の値を `x` にする。償却 $O(\log N)$
- `T get(int v) const`
  頂点 `v` の値を返す。$O(1)$
- `T fold(int u, int v)`
  パス `u -> v` 上の値を順番通りに集約する。両端点は連結とする。償却 $O(\log N)$
- `int find_first_false(int u, int v, F pred)`
  パス `u -> v` の累積値に対し、`pred` が初めて偽になる頂点を返す。最後まで真なら `-1`。両端点は連結とし、判定が $O(1)$ なら償却 $O(\log N)$
- `int dist(int u, int v)`
  パスの辺数を返す。両端点は連結とする。償却 $O(\log N)$
- `int jump(int u, int v, int k)`
  `u` から `v` へ `k` 辺進んだ頂点を返す。非連結の場合、または `k` が負かパス長を超える場合は `-1`。償却 $O(\log N)$

## 使い方
頂点番号は `0` 以上 `n` 未満とする。
辺の変更や `jump`、`dist` など、頂点の値を使わない操作だけなら `LinkCutTree<> lct(n);` を使う。

`set`、`get`、`fold`、`find_first_false` を使う場合は、モノイド `M` を指定して `LinkCutTree<M> lct(n);` を作る。
`M` に `using T`、`static T f(T, T)`、`static T e()` を定義する。
`f` は結合則を満たし、`e()` は単位元を返す。`T` にはコピー、代入、`swap` が必要。

頂点値は `set(v, x)` で更新し、`fold(u, v)` で `u` から `v` への順序付きパス集約を取る。
`fold` は非可換モノイドでも使える。
辺操作は `link(u, v)`、`cut(u, v)` を使う。
`jump(u, v, k)` は動的な辺変更の後でも呼べる。

頂点値の和を求めるモノイドは次のように定義する。

```cpp
struct SumMonoid {
    using T = long long;
    static T f(T a, T b) { return a + b; }
    static T e() { return 0; }
};

LinkCutTree<SumMonoid> lct(3);
lct.set(0, 2);
lct.set(1, 5);
lct.link(0, 1);
long long sum = lct.fold(0, 1);
```

### 境界探索
`find_first_false(u, v, pred)` は、`u` からの順序で累積値を判定する。`pred` は次の条件を満たすものとする。

- `pred(M::e())` は真。
- 同じ値には同じ結果を返す。
- 累積値を延ばしたとき、一度偽になれば以降も偽。

頂点値と `limit` が非負なら、和が `limit` を超える最初の頂点を次のように探せる。

```cpp
int first = lct.find_first_false(u, v, [&](long long sum) { return sum <= limit; });
```

### 根の変更
- `cut`・`fold`・`find_first_false`・`dist` は `u` を根にする。`cut` が失敗した場合や探索結果が `-1` の場合も同じ。
- `jump(u, v, k)` は `k >= 0` のとき、失敗時も含めて `u` を根にする。`k < 0` では状態を変更しない。
- `link(u, v)` は `u` を根にしてから `v` 側の木につなぐ。同じ木で失敗した場合も `u` が根になる。
- `get`・`set` は根を変更しない。
- `connected`・`lca` は根を変更しない。同じ頂点同士ではそれぞれ `true`・その頂点を返す。

他の木クエリ・UnionFind との使い分けは[木のパス・LCA・UnionFind の選び方](../../guides/tree_and_unionfind_guide.html)を参照。

## 実装上の補足
補助木には splay 木を使い、回転の直前に対象の頂点から子へ反転を伝える。
`jump` と `find_first_false` は補助木を下りながら、それぞれ部分木の大きさとパスの集約値を調べる。
内部の `push_stack` を廃止し、`Node` の左右の子を `l`、`r` から `child[0]`、`child[1]` に変更した。
