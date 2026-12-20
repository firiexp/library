---
title: 木の頂点加算・パス和
documentation_of: //tree/path/vertex_add_path_sum.cpp
---

## 説明
木の頂点に値を加算し、2頂点を結ぶパス上の値の総和を求める。

## できること
頂点数を $N$ とする。

- `VertexAddPathSum<T> tree(edges, values)`
  無向木の辺リスト `edges`（`vector<pair<int, int>>`）と頂点ごとの初期値 `values`（`vector<T>`）から構築する。時間・領域は $O(N)$
- `void add(int v, T x)`
  頂点 `v` の値に `x` を加える。$O(\log N)$
- `T query(int u, int v) const`
  頂点 `u` と `v` を結ぶパス上の値の総和を返す。両端の頂点も含む。$O(\log N)$

## 使い方
可換群の加算（`+`・`-`・`+=`・`-=`）を持ち、`T()` と `T(0)` が単位元になる型 `T` を使う。
パス上の最小値や非可換演算には `HeavyLightDecomposition` を使う。頂点番号は 0-indexed とする。

```cpp
vector<pair<int, int>> edges = { {0, 1}, {1, 2}, {1, 3} };
VertexAddPathSum<long long> tree(edges, {2, 4, 6, 8});
long long a = tree.query(0, 3);  // 14
tree.add(1, -3);
long long b = tree.query(2, 3);  // 15
```

## 実装上の補足
部分木への加算を差分 BIT に記録して根からのパス和を管理し、最近共通祖先でパスを分けて総和を求める。
