---
layout: page
title: Project Selection Problem のモデリング例
---

# Project Selection Problem のモデリング例

## 説明
[Project Selection Problem](../flow/min_cut/project_selection_problem.cpp.html) を使って、利益最大化・費用最小化・2 変数のペア制約を立式する手順をまとめる。
変数が 3 値以上の場合は [多値変数のProject Selection Problem](../flow/min_cut/multi_project_selection.cpp.html) を使う。

制約に矛盾がある場合は `solve()` が `-INF<T>` を返す。

## 利益最大化・依存制約・グループボーナス
項目を選ぶ（`1`）か選ばない（`0`）かで利益や依存関係があるときの典型例。
`add_all_true_profit`・`add_all_false_profit` は補助頂点を追加することがある。元の変数の値は `get_selected()` の先頭 `n` 個を参照する。

```cpp
ProjectSelectionProblem<long long> psp(3);
psp.add_true_profit(0, 10);            // x_0 = 1 で +10
psp.add_false_profit(1, 4);            // x_1 = 0 で +4
psp.add_if_then(0, 1);                 // x_0 = 1 なら x_1 = 1
psp.add_all_true_profit({1, 2}, 7);    // x_1 = x_2 = 1 で +7
psp.add_penalty(2, 0, 3);              // x_2 = 1 かつ x_0 = 0 で -3

auto best = psp.solve();
if (best != -INF<long long>) {
    const auto& sel = psp.get_selected();  // best = 17, sel[0..2] = {1, 1, 1}
}
```

## 費用最小化・2 変数のペアコスト
費用を最小化するときは、各費用の符号を反転して利益として登録し、`solve()` の返り値の符号を戻す。
2 変数の費用表 `(c00, c01, c10, c11)` は劣モジュラ条件

$$
c_{00} + c_{11} \le c_{01} + c_{10}
$$

を満たす必要がある。

```cpp
ProjectSelectionProblem<long long> psp(n);
for (int i = 0; i < n; ++i) {
    psp.add_false_profit(i, -cost0[i]);
    psp.add_true_profit(i, -cost1[i]);
}
// x_u = 1 かつ x_v = 0 で罰金 w (>= 0) を払う
psp.add_penalty(u, v, w);
// (x_u, x_v) の費用が (c00, c01, c10, c11)（c00 + c11 <= c01 + c10）
psp.add_pair_profit(u, v, -c00, -c01, -c10, -c11);

long long min_cost = -psp.solve();
```

## 二部グラフでの反転（優モジュラ制約の変換）
二部グラフの各辺 $u \in L, v \in R$ の費用が $c_{00} + c_{11} > c_{01} + c_{10}$ を満たすときは、右側の変数だけを反転する。
$(x_u, 1 - x_v)$ に対する費用表は `(c01, c00, c11, c10)` となり、劣モジュラ条件 $c_{01} + c_{10} \le c_{00} + c_{11}$ を満たす。
各費用の符号を変えて利益として登録する。右側の単体コストや強制制約でも `0` と `1` を入れ替える。

```cpp
psp.add_pair_profit(u, v, -c01, -c00, -c11, -c10);
```

すべての制約を登録し、`auto best = psp.solve();` で解く。
`const auto& sel = psp.get_selected();` とすると、元の割当は左側が `sel[u]`、右側が `1 - sel[v]` となる。
