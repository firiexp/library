---
title: 最小費用流(Primal-Dual)
documentation_of: //flow/min_cost_flow/primaldual.cpp
---

## 説明
始点 `s` から終点 `t` へ、上限を超えずに流せる最大流量とその最小費用を求める。流量ごとの最小費用を折れ点の列として求めることもできる。

## できること
頂点数を $N$、入力辺数を $M$、増加路の探索回数を $A$ とする。保持領域は $O(N + M)$。
1 回の探索にかかる時間を $O(D)$ とする。`C` が 64 bit 以下の符号付き整数なら $D = N + M$、それ以外なら $D = (N + M)\log(N + M)$ とする。

- `PrimalDual<F = long long, C = long long> mf(n)`
  頂点数 `n` で初期化する。$O(N)$
- `int add_edge(int u, int v, F cap, C cost)`
  容量 `cap`、単位流量あたりの費用 `cost` の有向辺を張り、辺 ID を返す。償却 $O(1)$
- `Edge get_edge(int id) const`
  辺 `id` の `from, to, capacity, cost, flow` を返す。`flow` は `from` から `to` へ流した量。$O(1)$
- `vector<Edge> edges() const`
  逆辺を除く全入力辺の情報を ID 順に返す。$O(M)$
- `pair<F, C> flow(int s, int t, F limit = INF<F>)`
  `limit` 以下で流せる最大流量とその最小費用を返す。流せないときは `{0, 0}`。$O(N + A D)$
- `vector<pair<F, C>> slope(int s, int t, F limit = INF<F>)`
  流量と最小費用の折れ点を `(0, 0)` から `limit` 以下の最大流量まで順に返す。同じ傾きが続く区間はまとめ、流せないときは `{(0, 0)}` を返す。$O(N + A D)$
- `void dijkstra(int s, int t = -1)`
  残余グラフで `s` からの被約費用の最短距離を `min_cost` に記録する。`t` を指定すると `t` の距離が確定した時点で打ち切る。$O(D)$

ポテンシャルの初期化 1 回につき、DAG で $O(N + M)$、一般のグラフで最悪 $O(N + NM)$ が別途かかる。負費用の辺を張ったときや、辺の追加や数値範囲の制約でポテンシャルを再計算するときに必要となる。

## 使い方
容量と流量の上限は非負とし、`flow` と `slope` には異なる始点と終点を指定する。残余容量が正の辺からなるグラフには、始点から到達できない部分も含めて負閉路があってはいけない。
`C` には、逆辺を含む各辺の費用、経路の費用、ポテンシャル、各段階の総費用を表せる符号付きの型を使う。`dijkstra` で取り出す被約費用の距離も `C` に収める。

```cpp
PrimalDual<long long, long long> mf(2);
mf.add_edge(0, 1, 2, -3);
mf.add_edge(0, 1, 1, 5);
long long need = 4;
auto [amount, cost] = mf.flow(0, 1, need);  // amount = 3, cost = -1
bool feasible = (amount == need);           // false
```

`flow` の代わりに `mf.slope(0, 1)` を呼ぶと、折れ点は `{(0, 0), (2, -6), (3, -1)}` となる。折れ点の間の整数流量に対する費用は線形補間で求められる。
どちらも残余グラフを更新する。続けて呼ぶと追加で流した量とその費用を返す。各辺の累計流量は `get_edge(id).flow` や `edges()` で取得できる。`slope` は途中の折れ点ごとの流量を保持しない。

`dijkstra(s)` の後、`prevv[v] == -1` なら `v` には到達できない。到達できる場合、元の費用での距離は `min_cost[v] + potential[v] - potential[s]` で得られる。

## 実装上の補足
初期ポテンシャルは DAG 部分を入次数 0 の頂点から順に緩和し、残った頂点に Bellman-Ford 法を適用して求める。辺が多いときは終点から逆向きにも探索し、最初の増加路を探す前にポテンシャルを調整する。
被約費用を使った Dijkstra 法では、64 bit 以下の符号付き整数費用に対して、頂点の位置を記録する Radix Heap を使う。
