---
title: 2-SAT
documentation_of: //graph/directed/twosat.cpp
---

## 説明
2-SAT の充足解を1つ求める。すべての充足解で値が同じ変数も判定できる。

## できること
補助変数を含む含意グラフの頂点数を $V$、辺数を $E$ とする。

- `TwoSAT sat(n, clauses = 0)`
  変数を `n` 個用意し、`clauses` 節分の領域を確保する。$O(1)$
- `int negate(int v) const`
  リテラル `v` の否定を返す。$O(1)$
- `void add_if(int u, int v)`
  含意 `u -> v` を加える。償却 $O(1)$
- `void add_or(int u, int v)`
  節 `u or v` を加える。償却 $O(1)$
- `void add_clause(int i, bool f, int j, bool g)`
  節 `(x_i == f) || (x_j == g)` を加える。`i, j` は元の変数番号 `0..n-1`。償却 $O(1)$
- `void fix(int i, bool value)`
  元の変数 `x_i` を `value` に固定する。償却 $O(1)$
- `void at_most_one(const vector<int>& literals)`
  与えたリテラルのうち真になるものを高々1つに制限する。候補数を $K$ として償却 $O(K)$ 時間・領域
- `void at_most_one(const vector<pair<int, bool>>& literals)`
  各 `(i, value)` を条件 `x_i == value` として扱い、成立する条件を高々1つに制限する。`i` は元の変数番号 `0..n-1`。候補数を $K$ として償却 $O(K)$ 時間・領域
- `vector<int> build()`
  すべての制約を満たす代入を元の `n` 変数について返す。充足不能なら空配列。$O(V+E)$ 時間・領域
- `optional<vector<int>> classify()`
  元の各変数について、常に真なら `1`、常に偽なら `0`、どちらも可能なら `-1` を返す。充足不能なら `nullopt`。
  一括到達判定に残す変数の個数を $Q$ とする。時間は $Q=0$ なら $O(V+E)$、それ以外は $O((V+E)\lceil Q/64\rceil)$。領域は $O(V+E)$

## 使い方
正リテラルを `0..n-1`、負リテラルを `negate(i)` で表す。
制約を追加したあと `build()` を呼び、返り値 `res[i]` を変数 `i` の真偽として使う。
`classify()` で複数の変数が `-1` でも、それらの値を自由に組み合わせられるとは限らない。

`x_i == a` と `x_j == b` が同時に成立してはいけない場合は、`sat.add_clause(i, !a, j, !b);` と書く。
`sat.fix(i, true);` は `x_i` を真に固定する。bool 引数は成立させたい値を表す。

`sat.at_most_one({ {0, true}, {1, false}, {2, true} });` は $x_0, \lnot x_1, x_2$ のうち真になるものを高々1つに制限する。
同じ制約をリテラル番号で書くと `sat.at_most_one({0, sat.negate(1), 2});` となる。
候補が $K \ge 3$ 個なら補助変数を $K-1$ 個追加する。元のリテラル番号は変わらない。
同じ条件やリテラルを複数回渡した場合は、それぞれの出現を数える。

補助変数を含む変数の総数と `clauses` はそれぞれ `INT_MAX / 2` 以下、辺数は `INT_MAX` 以下とする。
含意を加えるには `sat.add_if(u, v)`、解を求めるには `sat.build()` を使う。`sat.scc.add_edge()` と `sat.scc.build()` は廃止した。

```cpp
TwoSAT sat(4);
sat.fix(0, true);
sat.add_if(0, sat.negate(1));
sat.add_or(2, 3);
auto states = sat.classify(); // {1, 0, -1, -1}
```

## 実装上の補足
含意グラフを強連結成分に分解し、成分番号の大小で代入を決める。
`classify()` は縮約グラフの逆トポロジカル順に値が固定されるかを調べ、未確定の変数だけを一括到達判定に渡す。
