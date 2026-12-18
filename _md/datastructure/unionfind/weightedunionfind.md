---
title: 重み付きUnionFind(Weighted Union Find)
documentation_of: //datastructure/unionfind/weightedunionfind.cpp
---
## 説明
各頂点にポテンシャルを持たせた Union-Find である。
ポテンシャルは群 `G` を渡して定義する。群の積は `G::op`、逆元は `G::inv` に対応する。

## できること
頂点数を $N$、頂点 `v` のポテンシャルを $f(v)$ とし、群演算を $O(1)$ とする。

- `WeightedUnionFind<G> uf(n)`
  頂点数 `n` の Union-Find を作る。$O(N)$
- `int root(int v)`
  頂点 `v` の代表元を返す。償却 $O(\alpha(N))$
- `bool same(int u, int v)`
  `u` と `v` が同じ集合かを返す。償却 $O(\alpha(N))$
- `ConstraintResult unite(int u, int v, G::T w)`
  $f(u)^{-1}f(v) = w$（例: $f(v) - f(u) = w$）を追加し、`ConstraintResult{ok, merged}` を返す（`ok` は制約が整合したか、`merged` は新たに併合したか）。条件式では `ok` として判定できる。矛盾した制約は採用せず、既存の差分を保つ。償却 $O(\alpha(N))$
- `G::T weight(int v)`
  代表元から見た `v` のポテンシャルを返す。償却 $O(\alpha(N))$
- `G::T diff(int u, int v)`
  $f(u)^{-1}f(v)$（ 例: $f(v) - f(u)$ ）を返す。非連結では使わない。償却 $O(\alpha(N))$
- `optional<G::T> try_diff(int u, int v)`
  同じ集合なら `diff(u, v)` の値を返し、別の集合なら `nullopt` を返す。償却 $O(\alpha(N))$
- `int count() const`
  連結成分数を返す。$O(1)$
- `int size(int v)`
  `v` が属する集合サイズを返す。償却 $O(\alpha(N))$

## 使い方
下の加法群の例では、制約 $f(y) - f(x) = w$ を追加するときに `unite(x, y, w)` を呼ぶ。
矛盾した場合は `if (!uf.unite(x, y, w))` で分岐できる。既存の差分と一致する制約も成功として扱う。
連結が保証される場合は `diff(x, y)`、連結か分からない場合は `try_diff(x, y)` を使う。

```cpp
struct Group {
    using T = long long;
    static T op(T a, T b) { return a + b; }
    static T inv(T a) { return -a; }
    static T e() { return 0; }
};

WeightedUnionFind<Group> uf(2);
auto r1 = uf.unite(0, 1, 5);  // r1.ok == true,  r1.merged == true  (新規併合)
auto r2 = uf.unite(0, 1, 5);  // r2.ok == true,  r2.merged == false (既存の差分と一致)
auto r3 = uf.unite(0, 1, 6);  // r3.ok == false, r3.merged == false (矛盾・不採用)
auto d = uf.diff(0, 1);       // 5
```
