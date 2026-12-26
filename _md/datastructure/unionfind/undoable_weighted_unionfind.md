---
title: 重み付き rollback Union-Find
documentation_of: //datastructure/unionfind/undoable_weighted_unionfind.cpp
---

## 説明
頂点のポテンシャルに差分制約を追加し、任意の時点まで取り消せる。
非可換な群にも対応し、連結成分ごとに矛盾の有無を調べられる。

## できること
頂点数を $N$、頂点 `v` のポテンシャルを $p(v)$ とする。群 `G` の演算と要素のコピーには $O(1)$ 時間かかるとする。

- `UndoableWeightedUnionFind<G> uf(n)`
  制約のない `n` 頂点を作る。履歴を含めて時間・領域ともに $O(N)$
- `ConstraintResult unite(a, b, w)`
  $p(a)^{-1}p(b) = w$ を追加する。新たに成分を併合すれば `merged` は `true`。併合した場合と、既存の木から求めた差分が `w` と一致する場合に `ok` は `true` となる。返り値を条件式で使うと `ok` が評価される。償却 $O(\log N)$
- `bool consistent()`
  全制約が整合するかを返す。$O(1)$
- `bool consistent(v)`
  `v` の成分に矛盾がないかを返す。$O(\log N)$
- `bool same(a, b)`
  `a` と `b` が同じ成分に属するかを返す。$O(\log N)$
- `G::T diff(a, b)`
  $p(a)^{-1}p(b)$ を返す。`a` と `b` は同じ成分に属し、その成分に矛盾がない必要がある。$O(\log N)$
- `optional<G::T> try_diff(a, b)`
  `diff` と同じ差分を返す。成分が異なる場合や成分に矛盾がある場合は `nullopt` を返す。$O(\log N)$
- `int count()`
  連結成分数を返す。$O(1)$
- `int root(v)`, `int size(v)`
  `v` の成分の代表元、頂点数をそれぞれ返す。$O(\log N)$
- `int get_state()`
  取り消していない制約数を返す。冗長な制約や矛盾する制約も 1 件ずつ数える。$O(1)$
- `void undo()`
  直前の制約を 1 件取り消す。`get_state() > 0` とする。$O(1)$
- `int snapshot()`
  現在の制約数を保存し、その値を返す。$O(1)$
- `void rollback(state = -1)`
  制約数が `state` になるまで取り消す。引数を省くと、最後に保存した制約数（初期値 0）を超えた分を取り消す。取り消す範囲にある併合と各成分で最初の矛盾の合計を $k$ 件として $O(k+1)$

## 使い方
`G` に要素の型 `T`、積 `op(a, b)`、逆元 `inv(a)`、単位元 `e()` を定義し、`T` を等値比較できるようにする。
同時に保持する制約数は `int` に収まる必要がある。
`rollback` に取り消し後の制約数を指定するときは、`0 <= state <= uf.get_state()` とする。

整数の加法群では `unite(a, b, w)` で $p(b) - p(a) = w$ を追加する。

```cpp
struct AddGroup {
    using T = long long;
    static T op(T a, T b) { return a + b; }
    static T inv(T a) { return -a; }
    static T e() { return 0; }
};

UndoableWeightedUnionFind<AddGroup> uf(3);
int state = uf.snapshot();
auto r1 = uf.unite(0, 1, 5);  // r1.ok == true,  r1.merged == true
auto r2 = uf.unite(0, 1, 5);  // r2.ok == true,  r2.merged == false
auto r3 = uf.unite(0, 1, 6);  // r3.ok == false, r3.merged == false (成分が矛盾)
auto bad = uf.try_diff(0, 1); // nullopt
uf.undo();
uf.unite(1, 2, 3);
auto delta = uf.diff(0, 2);   // 8
uf.rollback(state);
```

以前の矛盾が残っているかは `consistent(v)` で調べる。

## 実装上の補足
経路圧縮をせず、サイズの小さい成分の根を大きい成分の根につなぐ。
取り消し用の履歴には併合と各成分で最初に生じた矛盾だけを記録する。
併合の記録は最大 $N-1$ 件。矛盾を記録した成分は、ほかの成分と併合しても矛盾したままになる。同じ頂点を含む成分で矛盾を重ねて記録することはないので、矛盾の記録は最大 $N$ 件に収まる。
