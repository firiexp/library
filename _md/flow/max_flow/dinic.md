---
title: Dinic法(Dinic)
documentation_of: //flow/max_flow/dinic.cpp
---

## 説明
Dinic 法で有向グラフまたは無向グラフの最大流を求める。

## できること
頂点数を $V$、辺数を $E$、最大容量を $U$ とする。

- `Dinic<T = long long, directed = true> mf(n)` : 頂点数 `n` のグラフを作る。`directed=false` なら無向辺を扱う。$O(V)$
- `int add_edge(int from, int to, T cap)` : 容量 `cap`（非負）の辺を追加し、追加順の ID を返す。償却 $O(1)$
- `T flow(int s, int t, T lim = INF<T>)` : 残余グラフで `s` から `t` へ最大 `lim` だけ流し、今回増えた流量を返す。$O(EV^2)$
- `T flow_scaling(int s, int t, T lim = INF<T>)` : 容量スケーリングで `s` から `t` へ最大 `lim` だけ流し、今回増えた流量を返す。`T` は整数型に限る。$O(VE \log U)$
- `Edge get_edge(int id) const` : `Edge{from, to, capacity, flow}` を返す。`flow` は登録方向への流量。$O(1)$
- `void change_edge(int id, T capacity, T flow)` : 指定した辺の容量と流量を変更する。有向辺では `0 <= flow <= capacity`、無向辺では `-capacity <= flow <= capacity` とする。$O(1)$
- `void reset_flow()` : 容量を保ったまま全辺の流量を 0 に戻す。$O(E)$
- `vector<Edge> edges() const` : 追加順で全辺の情報を返す。$O(E)$
- `vector<char> min_cut(int s) const` : 現在の残余グラフで `s` から到達可能な頂点を `true` で返す。最大流の計算後に呼ぶと最小カットの始点側になる。$O(V+E)$
- `vector<int> min_cut_sides(int s, int t) const` : 最大流の計算後に呼ぶと、各頂点が最小カットのどちら側にあるかを返す。常に始点側なら `0`、常に終点側なら `1`、どちらにもなり得るなら `2`。`s` から `t` への増加路が残っていれば空配列を返す。$O(V+E)$

## 使い方
無向辺（`directed = false`）には符号付き型を使う。
`change_edge` で流量を変えた後は、流量保存を満たすように調整するか `reset_flow()` を呼んでから再び流す。

```cpp
Dinic<long long, true> mf(n);
int id = mf.add_edge(u, v, capacity);
long long value = mf.flow_scaling(s, t);
auto e = mf.get_edge(id);
auto source_side = mf.min_cut(s);
auto sides = mf.min_cut_sides(s, t);
if (!sides.empty()) {
    bool always_source = sides[v] == 0;
    bool always_sink = sides[v] == 1;
    bool either = sides[v] == 2;
}
```

他のフロー・マッチングとの使い分けは[最短路・マッチング・フローの選び方](../../guides/shortest_path_and_matching_guide.html)を参照。

## 実装上の補足
`flow_scaling` は始点から出る辺の残余容量と `lim` から最初のしきい値を決める。
終点に届かなかったときは、探索中に容量が足りなかった辺の残余容量を使い、増加路が存在しないしきい値を飛ばす。
