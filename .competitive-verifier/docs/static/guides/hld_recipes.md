---
layout: page
title: HL分解とセグメント木の連携レシピ
---

# HL分解とセグメント木の連携レシピ

## 説明
[HL分解](../tree/path/hld.cpp.html) と [遅延セグメント木](../datastructure/segmenttree/lazysegtree.cpp.html)・[Segment Tree](../datastructure/segmenttree/segtree.cpp.html) を組み合わせて、辺クエリや非可換パス集約を処理する実装例をまとめる。

## 辺の初期値設定・パス加算・パス和（LazySegmentTree 連携）
辺 `(u, v)` の値は `hld.edge_index(u, v)` の位置に置き、パス・部分木クエリには `edge = true` を渡す。
`RangeAddSum` は `{和, 区間長}` を持つ区間加算・区間和モノイドとする。

```cpp
struct RangeAddSum {
    struct T { long long sum; int len; };
    using L = long long;
    static T f(T a, T b) { return {a.sum + b.sum, a.len + b.len}; }
    static T g(T a, L x) { return {a.sum + x * a.len, a.len}; }
    static L h(L a, L b) { return a + b; }
    static T e() { return {0, 0}; }
    static L l() { return 0; }
};

HeavyLightDecomposition hld(n);
for (auto [u, v, w] : edges) hld.add_edge(u, v);
hld.build();

vector<RangeAddSum::T> init(n, {0, 1});
for (auto [u, v, w] : edges) {
    init[hld.edge_index(u, v)] = {w, 1};
}
LazySegmentTree<RangeAddSum> seg(init);

// パス u - v 上の全辺に delta を加算
hld.path(u, v, [&](int l, int r) { seg.update(l, r, delta); }, true);

// パス u - v 上の辺重みの和
long long sum = hld.path_query(
    u, v, 0LL,
    [&](int l, int r) { return seg.query(l, r).sum; },
    [](long long x, long long y) { return x + y; },
    true);
```

## 非可換なパス集約（SegmentTree と path_query_ordered）
各頂点に一次関数 $f_v(x) = a_v x + b_v$ があり、パス `u -> v` の順に合成した $f_v(\dots f_u(x))$ を求める。
1 本の `SegmentTree` の各要素に「昇順合成 `fwd`」と「降順合成 `rev`」をペアで持たせると、`path_query_ordered` から向きに応じて取り出せる。`mint` は [modint](../math/modular/modint.cpp.html) とする。

```cpp
struct Linear {
    mint a, b;
};
struct DirAffineMonoid {
    struct T { Linear fwd, rev; };
    static Linear compose(Linear f, Linear g) {
        return {g.a * f.a, g.a * f.b + g.b}; // x -> g(f(x))
    }
    static T f(T l, T r) { return {compose(l.fwd, r.fwd), compose(r.rev, l.rev)}; }
    static T e() { return { {1, 0}, {1, 0} }; }
};

vector<DirAffineMonoid::T> init(n);
for (int v = 0; v < n; ++v) init[hld.id[v]] = { {a[v], b[v]}, {a[v], b[v]} };
SegmentTree<DirAffineMonoid> seg(init);

// 頂点 v の更新
seg.update(hld.id[v], { {na, nb}, {na, nb} });

// パス u -> v の合成結果に x を代入
Linear fn = hld.path_query_ordered(
    u, v, Linear{1, 0},
    [&](int l, int r) { return seg.query(l, r).fwd; },
    [&](int l, int r) { return seg.query(l, r).rev; },
    DirAffineMonoid::compose);
mint ans = fn.a * x + fn.b;
```
