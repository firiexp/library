---
title: 最小費用流(Primal-Dual)
documentation_of: //flow/min_cost_flow/primaldual.cpp
---

## 説明
`s` から `t` へ指定した流量を流すときの最小費用を求める。

## できること
頂点数を $N$、辺数を $M$とする。
グラフに負費用の辺があると、`flow` と `slope` の初期化に追加の時間がかかる。DAG では $O(N+M)$、それ以外では最悪 $O(NM)$。
容量が正の辺で作るグラフには、始点から到達できない部分も含めて負閉路があってはいけない。

- `PrimalDual<F, C> mf(n)`
  頂点数 `n` のネットワークを作る。$O(N)$
- `int add_edge(int u, int v, F cap, C cost)`
  容量 `cap`、費用 `cost` の有向辺を張り、0からの追加順の辺 ID を返す。償却 $O(1)$
- `Edge get_edge(int id) const`
  入力辺の `from, to, capacity, cost, flow` を返す。`capacity` と `cost` は登録時の容量と費用、`flow` は登録方向へ流した量。$O(1)$
- `vector<Edge> edges() const`
  追加順で全入力辺の情報を返す。逆辺は含めない。$O(M)$
- `C flow(int s, int t, F fl, int& ok)`
  流せた分の最小費用を返す。`ok` に `fl` を流し切れたかを代入する（流し切れれば `1`、そうでなければ `0`）。増加路を探索した回数を $A$ として、最悪 $O(N+A(N+M)\log(N+M))$
- `vector<pair<F, C>> slope(int s, int t, F limit = INF<F>)`
  流量と最小費用の、同じ傾きが続く区間はまとめた slope を返す。先頭は `(0, 0)`、末尾は `limit` 以下で流せた最大流量とその費用。最悪 $O(N+A(N+M)\log(N+M))$

## 使い方
辺を張ってから、異なる始点と終点を指定して `flow` または `slope` を1回呼ぶ。
総流量は `F` に収まること。`C` には逆辺の費用、ポテンシャル、被約費用、総費用とその計算途中の値を正確に表せる型を使う。
Dijkstra の距離は `INF<C>` 未満とする。

```cpp
PrimalDual<long long, long long> mf(2);
mf.add_edge(0, 1, 2, -3);
mf.add_edge(0, 1, 1, 5);
auto curve = mf.slope(0, 1);  // {(0, 0), (2, -6), (3, -1)}
```

折れ点の間の整数流量に対する費用は線形補間で求められる。流せる経路がない場合は `{(0, 0)}` を返す。

二部割当を復元するには、各候補の辺を容量1で追加し、返された ID と候補の組を保存する。
`flow` または `slope` の実行後、`mf.get_edge(id).flow == 1` となる辺に対応する組を集めれば、採用された割当を得られる。
要求量を流し切れなかった場合も、終了時点で各辺に流れた量を取得できる。

## 実装上の補足
負費用の辺があるときは、全頂点のポテンシャルを0とし、入次数0の頂点を順に取り除きながら辺を緩和する。残った頂点には Bellman-Ford 法を使う。
各増加路は被約費用を使った Dijkstra で求め、終点の距離が確定した時点で探索を打ち切る。
`dijkstra(s)` を単独で呼ぶと、到達可能な全頂点を探索する。頂点 `v` までの元の費用での距離は `min_cost[v] + potential[v] - potential[s]` で求められる。
