---
title: Jump on Tree
documentation_of: //tree/path/jump_on_tree.cpp
---

## 説明
木の経路上で指定した距離にある頂点や、最近共通祖先（LCA）を求める。

## できること
頂点数を $N$ とする。

- `JumpOnTree jt(n)`
  頂点数 `n` の木を作る。$O(N)$
- `void add_edge(int u, int v)`
  木辺を張る。償却 $O(1)$
- `void build(int root = 0)`
  根 `root` で前処理する。時間・領域 $O(N)$
- `int ancestor(int v, int k) const`
  `v` から根へ `k` 辺進んだ頂点を返す。存在しない場合は `-1`。$O(\log N)$
- `int lca(int u, int v) const`
  `u` と `v` の最近共通祖先を返す。$O(\log N)$
- `int dist(int u, int v) const`
  `u` と `v` の距離を返す。$O(\log N)$
- `int jump(int s, int t, int k) const`
  `s` から `t` へ `k` 辺進んだ頂点を返す。存在しない場合は `-1`。$O(\log N)$

## 使い方
辺を張って `build(root)` を 1 回呼び、その後に `jump(s, t, k)` や `lca(u, v)` を使う。

```cpp
JumpOnTree jt(n);
for (auto [u, v] : edges) {
    jt.add_edge(u, v);
}
jt.build(0);

int x = jt.jump(s, t, k);
```

## 実装上の補足
最大深さが 64 以下の木にはダブリングを使う。それより深い木は Heavy-Light Decomposition で分解し、同じパスに属する頂点を連続して格納する。
