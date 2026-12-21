---
title: 動的森のパス更新・集約(Lazy Link-Cut Tree)
documentation_of: //tree/dynamic_tree/lazy_link_cut_tree.cpp
---

## 説明
辺を追加・削除できる森で、パス上の頂点値を一括更新し、指定した向きに集約する。

`LazyLinkCutTree<M>` の `M` は値の結合とパスに適用する更新を定義する型である。`M::S` は頂点値と集約値の型、`M::F` は更新を表す作用の型とする。

例えば、各頂点値 $x$ を $ax+b$ に更新してパス上の和を求めるには、次の `AffineSum` を `M` に指定する。`sum` は和、`size` は頂点数を表す。

```cpp
struct AffineSum {
    struct S { long long sum, size; };
    struct F { long long a, b; };
    static S op(S l, S r) { return {l.sum + r.sum, l.size + r.size}; }
    static S e() { return {0, 0}; }
    static S mapping(F f, S x) { return {f.a * x.sum + f.b * x.size, x.size}; }
    static F composition(F f, F g) { return {f.a * g.a, f.a * g.b + f.b}; }
    static F id() { return {1, 0}; }
};
```

## できること
頂点数を $N$ とし、`M` の各演算は定数時間とする。`fold` と `apply` には同じ木の頂点を指定する。

- `LazyLinkCutTree<M> tree(n, value = M::e())`
  頂点 $0$ から $N-1$ を、値 `value` の孤立頂点として初期化する。$O(N)$
- `bool link(int u, int v)`
  `u` と `v` の間に辺を張る。同じ木なら `false` を返す。償却 $O(\log N)$
- `bool cut(int u, int v)`
  `u` と `v` を結ぶ辺を削除する。辺がなければ `false` を返す。償却 $O(\log N)$
- `void evert(int v)`
  `v` をその木の根にする。償却 $O(\log N)$
- `void set(int v, const S &value)`
  頂点 `v` の値を `value` にする。償却 $O(\log N)$
- `S get(int v)`
  頂点 `v` の値を返す。償却 $O(\log N)$
- `S fold(int u, int v)`
  両端を含むパス上の頂点値を `u` から `v` の順に結合して返す。償却 $O(\log N)$
- `void apply(int u, int v, const F &f)`
  両端を含むパス上の各頂点値に `f` を作用させる。償却 $O(\log N)$

## 使い方
`M::op(left, right)` は左の列に右の列をつないだときの集約値を返す。結合則を満たす演算を使い、`M::e()` を単位元とする。
`M::mapping(f, x)` は、列の各頂点に `f` を適用した後の集約値を更新前の集約値 `x` から求める。`M::composition(f, g)` は先に `g`、次に `f` を適用する合成で、`M::id()` は恒等作用を返す。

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
