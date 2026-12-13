---
title: 2-SAT
documentation_of: //graph/directed/twosat.cpp
---

## 説明
2-SAT の充足解を 1 つ求める。

## できること
- `TwoSAT sat(n)`
  変数数 `n` の 2-SAT を作る。$O(n)$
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
  全ての制約を満たす代入を元の `n` 変数について返す。充足不能なら空配列。通常の節数を $M$、`at_most_one` に渡した候補数の総和を $S$ として $O(n + M + S)$ 時間・領域
- `optional<vector<int>> classify()`
  元の各変数を、常に真なら `1`、常に偽なら `0`、どちらも可能なら `-1` に分類して返す。充足不能なら `nullopt`。
  補助変数を含む含意グラフの頂点数を $V$、辺数を $E$、ワード幅を $w = 64$ として、時間 $O((V + E)(n / w + 1))$、領域 $O(V + E)$

## 使い方
正リテラルを `0..n-1`、負リテラルを `negate(i)` で表す。
制約を追加したあと `build()` を呼び、返り値 `res[i]` を変数 `i` の真偽として使う。

`x_i == a` と `x_j == b` が同時に成立してはいけない場合は、`sat.add_clause(i, !a, j, !b);` と書く。
`sat.fix(i, true);` は `x_i` を真に固定する。bool 引数は成立させたい値を表す。

`sat.at_most_one({ {0, true}, {1, false}, {2, true} });` は $x_0, \lnot x_1, x_2$ のうち真になるものを高々1つに制限する。
同じ制約をリテラル番号で書くと `sat.at_most_one({0, sat.negate(1), 2});` となる。
補助変数は内部で確保され、追加前のリテラル番号は変わらない。
同じ条件やリテラルを複数回渡した場合は、それぞれの出現を数える。

```cpp
TwoSAT sat(4);
sat.fix(0, true);
sat.add_if(0, sat.negate(1));
sat.add_or(2, 3);
auto states = sat.classify(); // {1, 0, -1, -1}
```

## 実装上の補足
`build()` で $x_i$ と $\lnot x_i$ が同じ SCC に入ったら充足不能と判定する。
代入は SCC 番号の大小で決めている。

`classify()` は `build()` で充足可能と判定した後、各変数とその否定の間の到達可能性を両方向について一括で調べる。
$x_i$ から $\lnot x_i$ に到達すれば常に偽、逆方向に到達すれば常に真になる。
