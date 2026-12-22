---
title: ReRooting(全方位木DP)
documentation_of: //tree/subtree/rerooting.cpp
---

## 説明
木の各頂点を根にしたときの DP 値をまとめて求める。
辺の向きごとに異なるデータを指定できる。隣接する部分木の値は辺を追加した順にまとめるため、非可換な演算にも使える。

## できること
頂点数を $N$、最大次数を $\Delta$ とする。型 `T`、`U` のコピーと各演算は $O(1)$ とする。
領域は $O(N)$。返り値を除き、`solve()` が一時的に保持する `T` の個数は $O(\Delta)$。

- `ReRooting<M> rr(n)`
  `n` 頂点の空グラフを作る。辺がある場合は $2(N-1)$ が `int` に収まる必要がある。$O(N)$
- `int add_edge(int u, int v, const U& x)`
  無向辺を追加し、追加順に 0 から振った辺 ID を返す。両方向に `x` を使う。償却 $O(1)$
- `int add_edge(int u, int v, const U& x, const U& y)`
  無向辺を追加し、辺 ID を返す。`M::g` の第 2 引数には、`u` が親なら `x`、`v` が親なら `y` を渡す。償却 $O(1)$
- `pair<U, U>& edge_data(int id)`
  辺 `id` のデータ `{x, y}` への参照を返す。`const` な木からは読み取り専用の参照を返す。$O(1)$
- `vector<T> solve() const`
  頂点ごとに、その頂点を根にした DP 値を返す。辺データを更新した後も呼び出せる。`n == 0` なら空配列を返す。$O(N)$

## 使い方
空でない木では `solve()` の前に $N-1$ 本の辺を追加して木を作る。最後の辺を追加するときに $O(N)$ 時間で走査順を決める。
辺データの更新には従来の `G[v][j].val` に代えて `edge_data(id)` を使う。
`Node`、`n`、`G`、`dpl`、`dpr`、`offset` は公開しない。

`M` に頂点の DP 値の型 `T`、辺データの型 `U`、次の演算を定義する。
`T` と `U` はコピー構築でき、`T` には演算結果を代入できるものとする。

- `T f(const T& a, const T& b)` は結合則を満たす演算で、部分木の値をこの順でまとめる。
- `T e()` は `f` の単位元を返す。
- `T g(const T& a, const U& w)` は子側の DP 値 `a` と、親から子へ向かう辺のデータ `w` から、親で使う値を返す。`solve()` は各辺の両方向について `g` を 1 回ずつ呼ぶ。

次の例では各頂点から最も遠い頂点までの距離を求める。

```cpp
struct M {
    using T = long long;
    using U = long long;
    static T f(T a, T b) { return max(a, b); }
    static T g(T a, U w) { return a + w; }
    static T e() { return 0; }
};

ReRooting<M> rr(2);
int id = rr.add_edge(0, 1, 3, 7);
auto dp = rr.solve();
rr.edge_data(id).first = 5;
auto updated = rr.solve();
```

`dp` は `{3, 7}`、`updated` は `{5, 7}` となる。

## 実装上の補足
CSR 形式の隣接表と走査順を保存し、全方位木 DP を非再帰で行う。
子側と親側から渡す値を返り値の配列に順次書き込み、左右の累積値は頂点ごとに求める。
