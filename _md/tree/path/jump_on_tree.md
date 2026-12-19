---
title: Jump on Tree
documentation_of: //tree/path/jump_on_tree.cpp
---

## 説明
木の経路上で指定した距離にある頂点や、最近共通祖先（LCA）を求める。

## できること
頂点数を $N$ とする。距離は経路上の辺の本数と定義する。

- `JumpOnTree jt(n)`
  頂点数 `n` の木を作る。$O(N)$
- `void add_edge(int u, int v)`
  頂点 `u` と `v` の間に木辺を張る。$O(1)$
- `void build(int root = 0)`
  `root` を根として前処理する。根を変えて再構築できる。時間・領域 $O(N)$
- `int ancestor(int v, int k) const`
  `v` から根へ `k` 辺進んだ頂点を返す。存在しない場合は `-1`。$O(\log N)$
- `int lca(int u, int v) const`
  `u` と `v` の最近共通祖先を返す。$O(\log N)$
- `int dist(int u, int v) const`
  `u` と `v` の距離を返す。$O(\log N)$
- `int jump(int s, int t, int k) const`
  `s` から `t` へ `k` 辺進んだ頂点を返す。存在しない場合は `-1`。$O(\log N)$

## 使い方
各辺を 1 回ずつ追加して `build(root)` を呼び、その後にクエリを呼ぶ。構築後は `jt.depth[v]` で根から頂点 `v` までの距離を参照できる。

```cpp
JumpOnTree jt(4);
jt.add_edge(0, 1);
jt.add_edge(1, 2);
jt.add_edge(1, 3);
jt.build(0);
int x = jt.jump(2, 3, 1); // 1
int y = jt.jump(2, 3, 3); // -1
```

## 実装上の補足
隣接リストを持たず、各頂点の次数と隣接頂点の XOR から葉を順に削って親と深さを構築する。
浅い木ではダブリング、深い木では Heavy-Light Decomposition を使う。
