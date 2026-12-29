---
title: 動的グラフの頂点加算・連結成分総和 (オフライン)
documentation_of: //graph/dynamic/dynamic_graph_vertex_add_component_sum.cpp
---

## 説明
辺の追加・削除と頂点への加算を含むクエリ列をオフラインで処理し、指定した頂点を含む連結成分の総和を求める。

## できること
頂点数を $N$、クエリ数を $Q$、そのうち辺を追加する回数を $M$ とする。
辺の追加・削除でクエリ列を区切り、総和クエリを含む区間の数を $R$ とする。
$Q \le 2^{30}$ とし、時間セグメント木に登録する辺の延べ本数は符号なし 32 ビット整数に収まる必要がある。

- `DynamicGraphVertexAddComponentSum<T> graph(const vector<T>& a, int q)`
  初期頂点値 `a` とクエリ数 `q` を受け取って初期化する。$O(N+Q)$
- `void add_edge(int u, int v)`
  無向辺 $(u,v)$ を 1 本追加する。多重辺も追加できる。期待償却 $O(1)$
- `void erase_edge(int u, int v)`
  無向辺 $(u,v)$ を 1 本削除する。多重辺は 1 本だけ減る。存在する辺のみ指定する。期待償却 $O(1)$
- `void add_vertex(int v, T x)`
  頂点 `v` に `x` を足すクエリを登録する。償却 $O(1)$
- `void add_component_query(int v)`
  頂点 `v` が属する連結成分の総和クエリを登録する。償却 $O(1)$
- `vector<T> solve()`
  各総和クエリの答えを登録順に返す。総和クエリがなければ空配列を返す。時間 $O(N+(Q+M\log R)\log N)$、領域 $O(N+Q+M\log R)$

## 使い方
`T` には `bool` 以外の整数型を指定する。既定は `long long`。
初期値、加算する値、総和クエリの答えは `T` に収まる必要がある。
クエリを時系列順に `q` 個登録してから `solve()` を呼ぶ。

```cpp
DynamicGraphVertexAddComponentSum<> graph({1, 2, 3}, 4);
graph.add_edge(0, 1);
graph.add_component_query(0);
graph.add_vertex(1, 5);
graph.add_component_query(0);
auto ans = graph.solve();  // {3, 8}
```

## 実装上の補足
総和クエリを含む区間ごとに時間セグメント木の葉を 1 つ割り当て、辺の生存区間を登録する。
連結成分は rollback Union-Find で管理する。
頂点加算は次の総和クエリと同じ葉で 1 回だけ処理し、その頂点から根までの各ノードの部分木和を更新する。
同じ葉の頂点加算と総和クエリは登録順に処理する。
