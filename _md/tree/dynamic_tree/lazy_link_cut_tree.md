---
title: 動的森のパス更新・集約(Lazy Link-Cut Tree)
documentation_of: //tree/dynamic_tree/lazy_link_cut_tree.cpp
---

## 説明
辺を追加・削除できる森で、パス上の頂点値を一括更新し、指定した向きに集約する。

`LazyLinkCutTree<M>` の `M` は値の結合とパスに適用する更新を定義する型である。`M::T` は頂点値と集約値の型、`M::L` は更新を表す作用の型とする。

例えば、各頂点値 $x$ を $ax+b$ に更新してパス上の和を求めるには、次の `AffineSum` を `M` に指定する。`sum` は和、`size` は頂点数を表す。

```cpp
struct AffineSum {
    struct T { long long sum, size; };
    struct L { long long a, b; };
    static T f(T l, T r) { return {l.sum + r.sum, l.size + r.size}; }
    static T g(T x, L act) { return {act.a * x.sum + act.b * x.size, x.size}; }
    static L h(L old_act, L new_act) { return {new_act.a * old_act.a, new_act.a * old_act.b + new_act.b}; }
    static T e() { return {0, 0}; }
    static L l() { return {1, 0}; }
};
```

## できること
頂点数を $N$ とし、`M` の各演算は定数時間とする。`fold`・`apply`・`dist` には同じ木の頂点を指定する。

- `LazyLinkCutTree<M> tree(n, value = M::e())`
  頂点 $0$ から $N-1$ を、値 `value` の孤立頂点として初期化する。$O(N)$
- `LazyLinkCutTree<M> tree(values)`
  頂点値の配列 `const vector<T> &values` から孤立頂点として初期化する。$O(N)$
- `bool link(int u, int v)`
  `u` と `v` の間に辺を張る。同じ木なら `false` を返す。償却 $O(\log N)$
- `bool cut(int u, int v)`
  `u` と `v` を結ぶ辺を削除する。辺がなければ `false` を返す。償却 $O(\log N)$
- `void evert(int v)`
  `v` をその木の根にする。償却 $O(\log N)$
- `int get_root(int v)`
  `v` が属する木の根を返す。償却 $O(\log N)$
- `bool connected(int u, int v)`
  `u` と `v` が同じ木に属するかを返す。償却 $O(\log N)$
- `int lca(int u, int v)`
  現在の根に対する LCA を返す。非連結なら `-1`。償却 $O(\log N)$
- `int parent(int v)`
  現在の根に対する親を返す。根なら `-1`。償却 $O(\log N)$
- `void set(int v, const T &value)`
  頂点 `v` の値を `value` にする。償却 $O(\log N)$
- `T get(int v)`
  頂点 `v` の値を返す。償却 $O(\log N)$
- `T fold(int u, int v)`
  両端を含むパス上の頂点値を `u` から `v` の順に結合して返す。償却 $O(\log N)$
- `void apply(int u, int v, const L &act)`
  両端を含むパス上の各頂点値に `act` を作用させる。償却 $O(\log N)$
- `int dist(int u, int v)`
  `u` と `v` を結ぶパスの辺数を返す。償却 $O(\log N)$
- `int jump(int u, int v, int k)`
  `u` から `v` へ `k` 辺進んだ頂点を返す。非連結、または `k` が負かパス長を超える場合は `-1`。償却 $O(\log N)$

## 使い方
`M::f(left, right)` は左の列に右の列をつないだときの集約値を返す。結合則を満たす演算を使い、`M::e()` を単位元とする。
`M::g(x, act)` は、列の各頂点に `act` を適用した後の集約値を更新前の集約値 `x` から求める。`M::h(old_act, new_act)` は先に `old_act`、次に `new_act` を適用する合成で、`M::l()` は恒等作用を返す。

各頂点の初期値を $1$ とするには、和と頂点数の組 `{1, 1}` をコンストラクタに渡す。

```cpp
LazyLinkCutTree<AffineSum> tree(3, {1, 1});
tree.link(0, 1);
tree.link(1, 2);
tree.set(1, {4, 1});
tree.apply(0, 2, {2, 1});
long long sum = tree.fold(0, 2).sum;  // 15
```

## 実装上の補足
パスを表す補助木の各頂点は、部分木を順方向と逆方向に読んだ集約値を持つ。`fold` と `apply` はパスを取り出した時点の補助木の根を使う。パスの端点を根まで回転させる必要はない。

一重回転または二重回転の直前に、回転に参加する頂点だけが遅延更新と反転を子に伝える。回転の前後で部分木全体の頂点の並びは変わらないため、祖先に残る更新は後から伝えてよい。新しい根は元の根の集約値を引き継ぎ、下に移った頂点だけ集約値を計算し直す。
