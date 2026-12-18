---
title: 重み付き rollback Union-Find
documentation_of: //datastructure/unionfind/undoable_weighted_unionfind.cpp
---

## 説明
群上の差分制約 `inv(potential[a]) op potential[b] == w` を追加し、履歴の途中まで取り消せるUnionFind。
非可換な群にも対応し、成分ごと・全体の矛盾を管理する。

## できること
頂点数を $N$ とし、群演算を $O(1)$ とする。

- `UndoableWeightedUnionFind<G> uf(n)`：制約のない `n` 頂点を作る。$O(N)$
- `ConstraintResult unite(a, b, w)`：制約を 1 本登録し、`ConstraintResult{ok, merged}` を返す（`ok` は併合したか既存の差分と一致したか、`merged` は新たに併合したか）。条件式では `ok` として判定できる。償却 $O(\log N)$
- `consistent()` / `consistent(v)`：全制約 / `v` の成分が整合するかを返す。全体は $O(1)$、成分指定は $O(\log N)$
- `same(a, b)`：同じ成分かを返す。$O(\log N)$
- `G::T diff(a, b)`：同じ成分に属し、その成分に矛盾がないときに差分を返す。$O(\log N)$
- `optional<G::T> try_diff(a, b)`：別の成分に属するか、成分に矛盾があれば `nullopt` を返す。それ以外は差分を返す。$O(\log N)$
- `count()`：連結成分数を返す。$O(1)$
- `root(v)` / `size(v)`：成分の代表 / 頂点数を返す。$O(\log N)$
- `get_state()`：現在の制約数を返す。$O(1)$
- `undo()`：直前の1制約を取り消す。履歴が空でないことが前提。$O(1)$
- `int snapshot()`：現在の履歴長を保存し、その値を返す。$O(1)$
- `rollback(state = -1)`：履歴のサイズが `state` になるまで取り消す。引数を省いたときは、最後に保存した履歴長を超えた分だけ取り消す。戻す制約数を $k$ として $O(k)$

## 使い方
`G` に `using T`、結合演算 `op(a,b)`、逆元 `inv(a)`、単位元 `e()` を定義し、`T` を等値比較できるようにする。
整数の差分を扱う場合は、`T = long long` として次のように定義する。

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

成分に以前の矛盾が残っているかは `consistent(v)` で調べる。
整合する冗長制約と矛盾する制約も、それぞれ 1 操作として履歴に積む。

## 実装上の補足
経路圧縮せず、サイズの小さい根を大きい根につなぐ。
同時に保持した制約数の最大値を $S_{\max}$ として、領域は $O(N+S_{\max})$。
