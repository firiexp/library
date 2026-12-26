---
title: 最小費用流(Primal-Dual)
documentation_of: //flow/min_cost_flow/primaldual.cpp
---

## 説明
`s` から `t` へ指定上限以下で流せる最大流量と、そのときの最小費用を求める。流量ごとの最小費用を折れ点の列として求めることもできる。

## できること
頂点数を $N$、辺数を $M$、増加路の探索回数を $A$ とする。保持領域は $O(N + M)$。
負費用の辺があると、`flow`・`slope` の実行前のポテンシャル初期化に、DAG で $O(N + M)$、一般グラフで最悪 $O(NM)$ かかる。
容量が正の辺で作るグラフには、始点から到達できない部分も含めて負閉路があってはいけない。

- `PrimalDual<F = long long, C = long long> mf(n)`
  頂点数 `n` で初期化する。$O(N)$
- `int add_edge(int u, int v, F cap, C cost)`
  容量 `cap`、費用 `cost` の有向辺を張り、辺 ID を返す。償却 $O(1)$
- `Edge get_edge(int id) const`
  辺 `id` の `from, to, capacity, cost, flow` を返す。`flow` は `from -> to` 方向へ流した量。$O(1)$
- `vector<Edge> edges() const`
  `id` 順で全入力辺（逆辺を除く）の情報を返す。$O(M)$
- `pair<F, C> flow(int s, int t, F limit = INF<F>)`
  `limit` 以下で流せる最大流量と、その流量での最小費用を返す。流せる経路がなければ `{0, 0}`。最悪 $O(N + A(N + M)\log(N + M))$
- `vector<pair<F, C>> slope(int s, int t, F limit = INF<F>)`
  流量と最小費用の折れ点を返す。先頭は `(0, 0)`、末尾は `limit` 以下で流せた最大流量とその費用で、同じ傾きが続く区間はまとめる。最悪 $O(N + A(N + M)\log(N + M))$

## 使い方
辺を張ってから、異なる始点と終点を指定して `flow` または `slope` を呼ぶ。

```cpp
PrimalDual<long long, long long> mf(2);
mf.add_edge(0, 1, 2, -3);
mf.add_edge(0, 1, 1, 5);
auto [amount, cost] = mf.flow(0, 1);  // amount = 3, cost = -1
```

必要な流量が決まっている場合は `limit` を指定する。

```cpp
long long need = 4;
auto [amount, cost] = mf.flow(0, 1, need);  // amount = 3, cost = -1
bool feasible = (amount == need);           // false
```

`flow` の代わりに `mf.slope(0, 1)` を呼ぶと、折れ点は `{(0, 0), (2, -6), (3, -1)}` となり、折れ点間の整数流量に対する費用は線形補間で求められる。流せる経路がない場合は `{(0, 0)}` を返す。

実行後、各辺に流れた量は `get_edge(id).flow` や `edges()` で取得できる（要求量を流し切れなかった場合も同様）。`slope` は途中の折れ点ごとの流量を保持しない。

## 実装上の補足
負費用の辺があるときは、DAG 部分を入次数 0 の頂点から順に緩和し、残った頂点に Bellman-Ford 法を適用して初期ポテンシャルを求める。
増加路は被約費用を用いた Dijkstra 法で求め、終点への最短距離が確定した時点で探索を打ち切る。
`dijkstra(s)` を単独で呼ぶと到達可能な全頂点を探索し、頂点 `v` までの元の費用での距離は `min_cost[v] + potential[v] - potential[s]` で得られる。
