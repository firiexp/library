---
title: 取り消し可能な Union-Find
documentation_of: //datastructure/unionfind/undoableunionfind.cpp
---
## 説明
undo / rollback ができる Union-Find である。
併合1回あたりの変更点を保存し、直前の操作や保存した状態まで戻せる。

## できること
頂点数を $N$ とする。

- `UndoableUnionFind uf(n)`
  頂点数 `n` の Union-Find を作る。$O(N)$
- `int root(int v) const`
  頂点 `v` の代表元を返す。$O(\log N)$
- `bool same(int u, int v) const`
  `u` と `v` が同じ集合かを返す。$O(\log N)$
- `MergeResult unite(int u, int v)`
  `u` と `v` を併合し、`MergeResult{keep, absorbed}`（残る代表元と吸収される代表元）を返す。同じ集合なら `{root(u), -1}`。条件式では併合したときだけ真になる。償却 $O(\log N)$
- `int count() const`
  連結成分数を返す。$O(1)$
- `int size(int v) const`
  `v` が属する集合サイズを返す。$O(\log N)$
- `void undo()`
  直前の `unite` 1 回を取り消す。履歴が空でないことを前提とする。$O(1)$
- `int snapshot()`
  現在の履歴長を保存し、その値を返す。$O(1)$
- `int get_state() const`
  これまでの `unite` のうち、取り消していない回数を返す。同じ集合の併合も1回と数える。$O(1)$
- `void rollback(int state = -1)`
  履歴長が `state` になるまで取り消す。引数を省いたときは、最後に保存した履歴長（初期値0）を超えた分だけ取り消す。戻す `unite` の回数を $k$ として $O(k)$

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
経路圧縮をせず、`unite` 1 回あたりの変更点（高々 2 か所）を履歴に積んで `undo()` で戻す。
