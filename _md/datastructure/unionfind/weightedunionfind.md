---
title: 重み付きUnionFind(Weighted Union Find)
documentation_of: //datastructure/unionfind/weightedunionfind.cpp
---
## 説明
同じ集合に属する頂点間のポテンシャルの差を管理する。
新しい制約が既存の差と矛盾するかを判定できる。

## できること
頂点数を $N$、頂点 `v` のポテンシャルを $f(v)$ とする。
`G` はポテンシャルを表す群で、積 `op`、逆元 `inv`、単位元 `e` を定義する。積は可換でなくてもよい。
以下では群演算と `G::T` の等値比較を $O(1)$ とする。

- `WeightedUnionFind<G> uf(n)`
  頂点数 `n` の Union-Find を作る。時間・領域ともに $O(N)$
- `int root(int v)`
  頂点 `v` の代表元を返す。償却 $O(\alpha(N))$
- `bool same(int u, int v)`
  `u` と `v` が同じ集合かを返す。償却 $O(\alpha(N))$
- `ConstraintResult unite(int u, int v, G::T w)`
  制約 $f(u)^{-1}f(v) = w$ を追加し、`ConstraintResult{ok, merged}` を返す。償却 $O(\alpha(N))$
  - `ok` は制約が矛盾しないかを表す。矛盾する制約は採用しない。
  - `merged` は2つの集合を新たに併合したかを表す。
  - 条件式では `ok` の値を使う。
- `G::T weight(int v)`
  代表元を $r$ として $f(r)^{-1}f(v)$ を返す。償却 $O(\alpha(N))$
- `G::T diff(int u, int v)`
  $f(u)^{-1}f(v)$ を返す。`u` と `v` は同じ集合に属する必要がある。償却 $O(\alpha(N))$
- `optional<G::T> try_diff(int u, int v)`
  同じ集合なら `diff(u, v)` の値を返し、別の集合なら `nullopt` を返す。償却 $O(\alpha(N))$
- `int count() const`
  連結成分数を返す。$O(1)$
- `int size(int v)`
  `v` が属する集合の頂点数を返す。償却 $O(\alpha(N))$

## 使い方
加法群では `unite(x, y, w)` で $f(y) - f(x) = w$ を指定する。
整数を使う場合は群演算の途中の値も `G::T` に収まる必要がある。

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

## 実装上の補足
`unite` は同じ集合内の制約を $f(u)w = f(v)$ で判定する。
逆元の計算は同じ集合なら不要で、異なる集合を併合するときも高々1回で済む。
