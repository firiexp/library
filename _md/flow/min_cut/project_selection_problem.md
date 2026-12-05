---
title: Project Selection Problem
documentation_of: //flow/min_cut/project_selection_problem.cpp
---

## 説明
二値変数 $x_i \in \{0, 1\}$ に対する project selection problem を最大流で解く。
扱えるのは次の形の利益の和の最大化。

- `x_i = 1` のとき得る利益
- `x_i = 0` のとき得る利益
- `x_u = 1, x_v = 0` のとき払う罰金

`x_u = 1 -> x_v = 1` の依存制約もこの特別ケースとして表せる。

## できること
補助変数を含む変数数を $N$、登録した罰金・依存制約の数を $M$ とする。

- `ProjectSelectionProblem<T> psp(n)`
  変数数 `n` で初期化する。$O(N)$
- `int add_vertex()`
  補助変数を1つ追加して番号を返す。償却 $O(1)$
- `int size() const`
  補助変数を含む現在の変数数を返す。$O(1)$
- `void add_true_profit(int v, T x)`
  `x_v = 1` のとき利益 `x` を足す。$O(1)$
- `void add_false_profit(int v, T x)`
  `x_v = 0` のとき利益 `x` を足す。$O(1)$
- `void add_all_true_profit(const vector<int>& vs, T profit)`
  `vs` に含まれる変数がすべて1のとき利益 `profit` を足す。`profit >= 0` とする。償却 $O(|vs|)$
- `void add_all_false_profit(const vector<int>& vs, T profit)`
  `vs` に含まれる変数がすべて0のとき利益 `profit` を足す。`profit >= 0` とする。償却 $O(|vs|)$
- `void add_penalty(int x, int y, T cost)`
  変数 `x` が1、変数 `y` が0のとき罰金 `cost` を足す。`cost >= 0` とする。償却 $O(1)$
- `void add_pair_profit(int u, int v, T p00, T p01, T p10, T p11)`
  `(x_u, x_v) = (0,0), (0,1), (1,0), (1,1)` の利益を順に指定する。`p00 + p11 >= p01 + p10` が必要。償却 $O(1)$
- `void add_if_then(int x, int y)`
  変数 `x` が1なら変数 `y` も1となる制約を加える。償却 $O(1)$
- `void force_true(int v)`
  `x_v = 1` を強制する。$O(1)$
- `void force_false(int v)`
  `x_v = 0` を強制する。$O(1)$
- `T solve()`
  最大利益を返す。$O(N^2(N+M))$
- `const vector<int>& get_selected() const`
  直前の `solve()` の最適解を参照する。要素 `i` は `x_i = 1` なら `1`、そうでなければ `0`。$O(1)$

## 使い方
`ProjectSelectionProblem<long long> psp(n);` を作り、各利益と制約を追加してから `solve()` を呼ぶ。
各変数の割り当てが必要なら、`solve()` の後に `get_selected()` を参照する。
費用を最小化する場合は、各費用の符号を反転して利益として渡す。

```cpp
ProjectSelectionProblem<long long> psp(2);
psp.add_true_profit(0, 10);
psp.add_false_profit(1, 4);
psp.add_if_then(0, 1);
long long best = psp.solve();
const auto& sel = psp.get_selected();
```

費用最小化やペア制約・二部グラフ反転などの応用例は[Project Selection Problem のモデリング例](../../guides/project_selection_modeling.html)を参照。

## 実装上の補足
正の利益を始点側、負の利益を終点側に張り、`x=1, y=0` の罰金を `x -> y` の辺に乗せる最大重み閉包として解く。
`add_all_true_profit`・`add_all_false_profit` は内部で補助頂点を追加することがあり、`get_selected()` にはその補助頂点も含まれる。
依存制約や強制制約には容量 `INF<T>` の辺を使うため、実行可能解の最小カット容量は `INF<T>` 未満に収める。
