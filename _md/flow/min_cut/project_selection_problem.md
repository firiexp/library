---
title: Project Selection Problem
documentation_of: //flow/min_cut/project_selection_problem.cpp
---

## 説明
二値変数 $x_i \in \{0, 1\}$ の値を選び、次の利益の合計から罰金を引いた値を最大化する。

- `x_i = 1` のとき得る利益
- `x_i = 0` のとき得る利益
- `x_u = 1, x_v = 0` のとき払う罰金

`x_u = 1 -> x_v = 1` という依存制約や、変数の値を固定する制約も扱える。

## できること
補助変数を含む変数の個数を $N$、変数間の罰金と依存制約の本数を $M$ とする。
$M$ はペア利益や複数の変数に対する利益を変換した後に数え、自己ループと罰金 $0$ の辺は除く。`int` が32ビットのとき $M<2^{30}$ とする。
罰金と依存制約を有向辺で表した制約グラフから、葉と入辺・出辺が 1 本ずつの頂点を順に取り除く。
残った辺の本数を $E$、その端点となる頂点の個数を $V$ とする。

- `ProjectSelectionProblem<T = long long> psp(n)`
  `n` 個の変数で初期化する。$O(N)$
- `int add_vertex()`
  補助変数を1つ追加して番号を返す。償却 $O(1)$
- `int size() const`
  補助変数を含む現在の変数の個数を返す。$O(1)$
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
  最大利益を返す。制約が矛盾するか、最小損失が `INF<T>` 以上なら `-INF<T>` を返す。
  作業領域は $O(N+M)$。時間は制約グラフが森なら $O(N+M)$、一般には $O(N+M+V^2E)$
- `const vector<int>& get_selected() const`
  直前の `solve()` の割り当てを補助変数も含めて返す。すべての最適解で $1$ になる変数だけが `1`、ほかは `0`。失敗時は空配列を返す。$O(1)$

## 使い方
`ProjectSelectionProblem<long long> psp(n);` を作り、各利益と制約を追加してから `solve()` を呼ぶ。
費用を最小化する場合は、各費用の符号を反転して利益として渡す。
`T` には、利益や罰金の加減算とペア利益の変換の途中結果が収まる符号付き整数型を使う。

ペア利益を変数ごとの利益と罰金に分けた後、罰金と制約を無視した最大利益からの減少分を損失とする。
実行可能な割り当てのうち最小の損失より大きくなるように `INF<T>` を定める。
最大利益自体が `-INF<T>` になる場合も、変数があれば `get_selected()` が空かどうかで失敗と区別できる。

```cpp
ProjectSelectionProblem<long long> psp(2);
psp.add_true_profit(0, 10);
psp.add_false_profit(1, 4);
psp.add_if_then(0, 1);
auto best = psp.solve();
if (best != -INF<long long>) {
    const auto& sel = psp.get_selected();  // best = 10, sel = {1, 1}
}
```

費用最小化やペア制約・二部グラフ反転などの応用例は[Project Selection Problem のモデリング例](../../guides/project_selection_modeling.html)を参照。

## 実装上の補足
葉の除去と直列の辺の縮約を繰り返し、残ったグラフに Dinic 法を使う。
`add_all_true_profit` と `add_all_false_profit` は `vs.size() > 1` かつ `profit > 0` なら補助変数を 1 つ追加する。
