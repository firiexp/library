---
layout: page
title: 遅延セグメント木の代表的なモノイド定義と境界探索
---

# 遅延セグメント木の代表的なモノイド定義と境界探索

## 説明
[遅延セグメント木](../datastructure/segmenttree/lazysegtree.cpp.html) でよく使うモノイド定義と境界探索の実装例をまとめる。
作用素の合成順は `h(古い作用, 新しい作用)` であり、`L` には等値比較（`==`）が必要。
コード中の `INF<long long>` はテンプレートの定数、`mint` は [modint](../math/modular/modint.cpp.html) とする。

## 区間加算・区間最小値
区間に定数を加算し、区間の最小値を取得する。最大値なら `min` を `max`、`e()` を `-INF<long long>` に変える。

```cpp
struct RangeAddMin {
    using T = long long;
    using L = long long;
    static T f(T a, T b) { return min(a, b); }
    static T g(T a, L x) { return a + x; }
    static L h(L a, L b) { return a + b; }
    static T e() { return INF<long long>; }
    static L l() { return 0; }
};

LazySegmentTree<RangeAddMin> seg(vector<long long>{5, 2, 7, 3});
seg.update(1, 4, -2);
long long mn = seg.query(0, 3); // 0
```

## 区間更新・区間最大値
区間の値を一括で書き換え、区間の最大値を取得する。未作用の番兵に `INF<long long>` を使う（更新値として `INF<long long>` を渡さないこと）。

```cpp
struct RangeAssignMax {
    using T = long long;
    using L = long long;
    static T f(T a, T b) { return max(a, b); }
    static T g(T a, L x) { return x == l() ? a : x; }
    static L h(L a, L b) { return b == l() ? a : b; }
    static T e() { return -INF<long long>; }
    static L l() { return INF<long long>; }
};

LazySegmentTree<RangeAssignMax> seg(vector<long long>{5, 2, 7, 3});
seg.update(0, 3, 4);
long long mx = seg.query(1, 4); // 4
```

## 区間更新・区間和
区間の値を一括で書き換え、区間の総和を取得する。各要素を `{和, 区間長}` で持ち、初期配列では区間長を `1` にする。

```cpp
struct RangeAssignSum {
    struct T { long long sum; int len; };
    using L = long long;
    static T f(T a, T b) { return {a.sum + b.sum, a.len + b.len}; }
    static T g(T a, L x) { return x == l() ? a : T{x * a.len, a.len}; }
    static L h(L a, L b) { return b == l() ? a : b; }
    static T e() { return {0, 0}; }
    static L l() { return INF<long long>; }
};

vector<RangeAssignSum::T> init(n);
for (int i = 0; i < n; ++i) init[i] = {a[i], 1};
LazySegmentTree<RangeAssignSum> seg(init);
seg.update(l, r, v);
long long s = seg.query(ql, qr).sum;
```

## 区間アフィン変換・区間和
区間内の各値 $x$ を $bx + c$ に更新し、区間の総和を取得する。各要素は `{和, 区間長}`、作用素は `{b, c}` とする。

```cpp
struct RangeAffineSum {
    struct T { mint sum; int len; };
    struct L {
        mint b, c;
        bool operator==(const L& o) const { return b == o.b && c == o.c; }
    };
    static T f(T x, T y) { return {x.sum + y.sum, x.len + y.len}; }
    static T g(T x, L p) { return {x.sum * p.b + p.c * x.len, x.len}; }
    static L h(L p, L q) { return {p.b * q.b, p.c * q.b + q.c}; }
    static T e() { return {0, 0}; }
    static L l() { return {1, 0}; }
};

vector<RangeAffineSum::T> init(n);
for (int i = 0; i < n; ++i) init[i] = {a[i], 1};
LazySegmentTree<RangeAffineSum> seg(init);
seg.update(l, r, {b, c});
mint s = seg.query(ql, qr).sum;
```

## 境界探索
要素がすべて非負のとき、左端 `l` から区間和が `limit` 以下に収まる最大の右端を $O(\log N)$ で求める。
述語は単位元で `true` になり、区間を伸ばすと `true` から `false` への変化が高々 1 回になる条件を渡す。

```cpp
int r = seg.search_right(l, [&](const auto& x) { return x.sum <= limit; });
```
