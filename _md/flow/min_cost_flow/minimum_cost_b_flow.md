---
title: 最小費用b-flow(Min-Cost b-Flow)
documentation_of: //flow/min_cost_flow/minimum_cost_b_flow.cpp
---

## 説明
各頂点に収支 `b[v]`、各有向辺に下限 `lower`・上限 `upper`・単位費用 `cost` を持つ最小費用 `b-flow` を解く。
各頂点で「流出量 − 流入量 = `b[v]`」を満たす流れのうち、総費用が最小のものを求める。
`b[v]` が正なら供給、負なら需要を表す。

## できること
頂点数を $N$、辺数を $M$、各辺の上限と下限の差の上界を $U \ge 2$ とする。
`Flow` と `Cost` には64ビット以下の符号付き整数型を使う。
収支、距離、ポテンシャルと最終的な総費用は `__int128_t` に収まるものとする。

- `MinimumCostBFlow<Flow = long long, Cost = long long> g(n)`
  頂点数 `n` のインスタンスを作る。$O(N)$
- `void add_supply(int v, Flow x)`
  頂点 `v` に供給 `x` を足す。$O(1)$
- `void add_demand(int v, Flow x)`
  頂点 `v` に需要 `x` を足す。$O(1)$
- `int add_edge(int from, int to, Flow lower, Flow upper, Cost cost)`
  `lower <= upper` を満たす有向辺を追加し、辺番号を返す。下限と費用は負でもよい。初期流量は上下限の範囲で $0$ に最も近い値とする。償却 $O(1)$
- `pair<bool, __int128_t> solve()`
  実行可能なら `{true, 最小費用}`、不可能なら `{false, その時点の流量の総費用}` を返す。
  成功・失敗にかかわらず、再実行では更新後の流量・残りの需給・ポテンシャルを引き継ぐ。辺や需給を追加した場合は、追加分を含む問題を解く。
  最悪 $O(N+M(N+M\log M)\log U)$ 時間、$O(N+M)$ 空間
- `Edge get_edge(int i) const`
  追加順で `i` 番目の辺の始点 `from`、終点 `to`、下限 `lower`、上限 `cap`、流量 `flow`、費用 `cost` を返す。$O(1)$
- `vector<Flow> get_flows() const`
  追加順の各辺の流量を返す。$O(M)$
- `vector<__int128_t> get_potential() const`
  `solve()` 成功後、辺や需給を変更する前に呼ぶ。最適解に対応する頂点ポテンシャル $p$ の一例を返す。
  費用 $c$ の辺 $u \to v$ では、流量が上限未満なら $p_v - p_u \le c$、下限を上回るなら $p_v - p_u \ge c$ を満たす。$O(N)$

## 使い方
1. `MinimumCostBFlow<long long, long long> g(n);` を作る
2. 各頂点の収支を `add_supply` / `add_demand` で入れる
3. 各辺を `add_edge(from, to, lower, upper, cost)` で追加する
4. `auto [ok, cost] = g.solve();` を呼ぶ
5. `ok == true` なら `get_flows()` で各辺流量を取得する

```cpp
MinimumCostBFlow<> g(3);
g.add_supply(0, 2);
g.add_demand(2, 2);
g.add_edge(0, 1, 1, 2, 3);
g.add_edge(1, 2, 0, 2, 4);
g.add_edge(0, 2, 0, 2, 10);
auto [ok, cost] = g.solve();  // ok == true, cost == 14
auto flows = g.get_flows();   // {2, 2, 0}
```

## 実装上の補足
容量スケーリングで各頂点の残余辺を容量が $\Delta$ 以上・$\Delta$ 未満・$0$ の3区間に分けて管理し、縮約費用が $0$ の辺が作る DAG 上でまとめて流量を送る。
逆辺の費用は符号反転の桁溢れを避ける形で保持するため、`cost` が `Cost` の最小値でも扱える。
