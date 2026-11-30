---
title: ReRooting(全方位木DP)
documentation_of: //tree/subtree/rerooting.cpp
---

## 説明
木上の各頂点を根とみなした DP 値をまとめて求める。
辺ごとの遷移 `g` と、部分木結果のマージ `f` を与えると、全頂点の答えを計算する。

## できること
頂点数を $N$ とし、`f` と `g` の計算は $O(1)$ とする。

- `ReRooting<M> rr(n)`
  頂点数 `n` の木を作る。$O(N)$
- `void add_edge(int u, int v, const U& x)`
  無向辺を追加する。両方向に同じ辺データ `x` を持たせる。償却 $O(1)$
- `void add_edge(int u, int v, const U& x, const U& y)`
  無向辺を追加する。`M::g` の第2引数には、`u` が親なら `x`、`v` が親なら `y` を渡す。償却 $O(1)$
- `vector<T> solve()`
  各頂点を根にした DP 値を返す。呼ぶたびに現在の辺データから再計算する。時間・領域 $O(N)$

## 使い方
`M` に頂点の DP 値の型 `T`、辺データの型 `U`、演算 `f`・`g`・`e` を定義する。
`f` は兄弟部分木の DP 値をマージする。結合則を満たし、`e()` はその単位元とする。マージは各頂点の隣接リスト `G[v]` の順に行う。
`M::g(a, w)` は子側の DP 値 `a` と親から子へ向かう辺のデータ `w` を受け取り、親でマージする値を返す。
次の例では辺の向きごとに非負の重みを与え、各頂点から最も遠い頂点までの距離を求める。

```cpp
struct M {
    using T = long long;
    using U = long long;
    static T f(T a, T b) { return max(a, b); }
    static T g(T a, U w) { return a + w; }
    static T e() { return 0; }
};

ReRooting<M> rr(2);
rr.add_edge(0, 1, 3, 7);
auto dp = rr.solve();  // dp[0] = 3, dp[1] = 7
```

## 実装上の補足
親から子への順序を作り、逆順で子側の DP、順方向で親側の DP と全根の答えを計算する。
各方向の辺に対する `g` は1回ずつ評価し、左右累積で隣接リスト順を保ってマージする。
左右累積はそれぞれ 1 本の連続配列に保持し、頂点ごとの確保を避ける。空でない木では各配列の要素数は $3N-2$、作業領域全体は $O(N)$。
内部配列 `dpl` / `dpr` は `vector<T>` で、頂点 `v` の累積値は `offset[v]` から始まる。
走査順と親辺の番号も配列に保持する。再帰を使わないため、深い木でも入力サイズに応じたネイティブスタックの調整は不要。
