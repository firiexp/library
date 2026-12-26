---
title: 下限制約付きフロー
documentation_of: //flow/max_flow/maxflow_lower_bound.cpp
---

## 説明
各辺に流量の下限と上限がある有向グラフで、最大・最小の `s-t` 流や、すべての頂点で流入量と流出量が等しい循環フローを求める。

## できること
頂点数を $V$、辺数を $E$ とする。
`s-t` 流では異なる頂点 `s`, `t` を指定し、`s` からの正味流出量が非負の解を対象とする。

- `MaxFlowLowerBound<T = long long> g(n)`
  頂点数 `n` のグラフを作る。容量型 `T` には符号付き整数型を使う。$O(1)$
- `void add_edge(int from, int to, T lower, T upper)`
  `from` から `to` に 下限 `lower`、上限 `upper` とする辺を追加する。自己ループ・多重辺も扱う。償却 $O(1)$
- `pair<bool, T> max_flow(int s, int t) const`
  実行可能なら `{true, 最大流量}`、不能なら `{false, 0}` を返す。時間 $O(V^2(V+E))$、領域 $O(V+E)$
- `pair<bool, T> min_flow(int s, int t) const`
  実行可能なら `{true, 最小流量}`、不能なら `{false, 0}` を返す。時間 $O(V^2(V+E))$、領域 $O(V+E)$
- `Result max_flow_with_edges(int s, int t) const`
  最大流量を `value`、各辺の流量を `edge_flow` に格納して返す。時間 $O(V^2(V+E))$、領域 $O(V+E)$
- `Result min_flow_with_edges(int s, int t) const`
  最小流量と各辺の流量を、最大流と同じ形式で返す。時間 $O(V^2(V+E))$、領域 $O(V+E)$
- `Result circulation() const`
  循環流が存在すれば、各辺の流量を `edge_flow` に格納して返す。`value` は $0$。時間 $O(V^2(V+E))$、領域 $O(V+E)$

`Result` の `exists` は解が存在するかを示す。`edge_flow` の順序は辺の追加順と一致する。解がなければ `{false, 0, {}}` を返す。

## 使い方
```cpp
MaxFlowLowerBound<long long> g(2);
g.add_edge(0, 1, 3, 5);
g.add_edge(1, 0, 1, 3);
auto [ok, minimum] = g.min_flow(0, 1);  // {true, 0}
auto result = g.circulation();           // result.edge_flow = {3, 3}
```

## 実装上の補足
下限を頂点の需要に変換し、Dinic 法で実行可能なフローを求める。`s-t` 流では `t` から `s` への補助辺を加え、実行可能なフローを得てから補助辺を除いて流量を調整する。
容量、正の需要の合計、求める流量は `INF<T>` 以下とし、中間計算は `T` の範囲に収める。
