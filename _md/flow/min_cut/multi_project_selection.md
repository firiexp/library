---
title: 多値変数のProject Selection Problem
documentation_of: //flow/min_cut/multi_project_selection.cpp
---

## 説明
変数ごとに整数ラベル $x_i \in \{0,\ldots,k_i-1\}$ を選ぶ。制約を満たす割当のうち、単項費用と Monge な二項費用の総和が最小になるものを求める。

## できること
ラベル数の総和を $K=\sum_i k_i$、最小カットに使うグラフの頂点数を $V$、辺数を $E$ とする。

- `MultiProjectSelection<Cost = long long> p(const vector<int>& counts)`
  変数 $i$ に `counts[i]` 個のラベルを用意する。各変数のラベル数は1以上とする。$O(K)$
- `void add_unary_cost(int v, const vector<Cost>& cost)`
  長さ $k_v$ の `cost` を渡し、$x_v=a$ のときの費用に `cost[a]` を加える。$O(k_v)$
- `void add_pair_cost(int u, int v, const vector<vector<Cost>>& cost)`
  $k_u$ 行 $k_v$ 列の費用表 $g$ を渡し、費用に $g(x_u,x_v)$ を加える。隣接するどの $2\times 2$ 部分表も Monge 条件 $g(a,b)+g(a+1,b+1)\le g(a+1,b)+g(a,b+1)$ を満たす必要がある。償却 $O(k_u k_v)$
- `void add_abs_diff(int u, int v, Cost weight = 1)`
  費用に $\mathrm{weight}\,|x_u-x_v|$ を加える。`weight` は非負とする。償却 $O(1)$
- `void add_leq(int u, int v, int offset = 0)`
  制約 $x_u\le x_v+\mathrm{offset}$ を加える。償却 $O(1)$
- `void forbid(int v, int a)`
  変数 $v$ のラベル `a` を禁止する。$O(1)$
- `optional<Result> solve() const`
  最小費用 `cost`（`Cost`）と、その費用を達成する割当 `labels`（`vector<int>`）を返す。制約を満たす割当がなければ `nullopt`。
  最小費用は `Cost` に収まるものとする。費用の差分と累積和、費用を表す辺の容量の総和に1を加えた値は `__int128_t` の範囲内とする。
  単項費用と `forbid` だけなら $O(K)$、一般には $O(K+V^2 E)$

## 使い方
費用の型 `Cost`（既定は `long long`）には符号付き整数型を指定する。より広い範囲が必要なら `MultiProjectSelection<__int128_t>` を使う。単項費用と二項費用には負の値も使える。

```cpp
MultiProjectSelection<> p({3, 2});
p.add_unary_cost(0, {3, -2, 0});
p.add_pair_cost(0, 1, {
    {0, 1}, {1, 0}, {4, 1}
});
p.add_leq(0, 1);
if (auto result = p.solve()) {
    const auto& [cost, labels] = *result;
}
```

この例では `cost` は `-2`、`labels` は `{1, 1}` になる。

## 実装上の補足
`solve` で各変数をしきい値 $x_i\ge a$ の頂点列に展開し、Dinic 法で最小カットを求める。
容量の上限に応じて `int`、`long long`、`__int128_t` を使い分ける。
単項費用と禁止ラベルだけなら変数ごとに最小費用のラベルを選ぶ。
