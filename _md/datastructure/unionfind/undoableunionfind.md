---
title: 取り消し可能な Union-Find
documentation_of: //datastructure/unionfind/undoableunionfind.cpp
---
## 説明
直前の併合操作を取り消したり、保存した時点まで戻したりできる Union-Find。

## できること
頂点数を $N$ とする。同じ集合に属する頂点同士への `unite` も1回の操作と数える。

- `UndoableUnionFind uf(n)`
  頂点数 `n` の Union-Find を作る。時間 $O(N)$、履歴を含む領域 $O(N)$
- `int root(int v) const`
  頂点 `v` の代表元を返す。$O(\log N)$
- `bool same(int u, int v) const`
  `u` と `v` が同じ集合かを返す。$O(\log N)$
- `MergeResult unite(int u, int v)`
  `u` と `v` を併合し、`MergeResult{keep, absorbed}`（残る代表元と吸収される代表元）を返す。同じ集合なら `{root(u), -1}`。条件式では併合したときだけ真になる。$O(\log N)$
- `int count() const`
  連結成分数を返す。$O(1)$
- `int size(int v) const`
  `v` が属する集合サイズを返す。$O(\log N)$
- `void undo()`
  直前の `unite` を1回取り消す。`get_state() > 0` のときに使える。$O(1)$
- `int snapshot()`
  現在の `get_state()` の値を保存して返す。$O(1)$
- `int get_state() const`
  これまでの `unite` のうち、取り消していない回数を返す。$O(1)$
- `void rollback(int state = -1)`
  `get_state()` が `state` になるまで操作を取り消す。引数を省くと、最後に保存した操作回数（初期値0）を超えた分だけ取り消す。取り消す操作のうち、異なる集合を併合した回数を $k$ として $O(k+1)$

## 使い方
分岐探索や offline dynamic connectivity の DFS で、辺を追加して潜ってから `rollback(state)` で戻す形で使う。

```cpp
UndoableUnionFind uf(4);
int state = uf.snapshot();
auto r = uf.unite(0, 1);     // 真, r.keep == 0, r.absorbed == 1
auto same = uf.unite(1, 0);  // 偽, same.keep == 0, same.absorbed == -1
uf.rollback(state);
```

## 実装上の補足
経路圧縮は行わない。異なる集合を併合したときだけ、両方の代表元とサイズ、操作番号を記録する。
同じ集合に対する併合では操作番号だけを進める。`rollback` は指定した番号より新しい記録を取り消す。
異なる集合を併合するたびに集合数が1つ減るため、記録の数は頂点数を超えない。
