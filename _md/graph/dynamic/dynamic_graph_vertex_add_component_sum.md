---
title: 動的グラフの頂点加算・連結成分総和 (オフライン)
documentation_of: //graph/dynamic/dynamic_graph_vertex_add_component_sum.cpp
---

## 説明
辺の追加・削除と頂点への加算を含むクエリ列をオフラインで処理し、指定した頂点を含む連結成分の総和を求める。

## できること
頂点数を $N$、クエリ数を $Q$、そのうち辺を追加する回数を $M$ とする。

- `DynamicGraphVertexAddComponentSum<T> graph(const vector<T>& a, int q)`
  初期頂点値 `a` とクエリ数 `q` を受け取って初期化する。$O(N+Q)$
- `void add_edge(int u, int v)`
  現在存在しない辺 $(u,v)$ の追加を登録する。償却 $O(1)$
- `void erase_edge(int u, int v)`
  現在存在する辺 $(u,v)$ の削除を登録する。償却 $O(1)$
- `void add_vertex(int v, T x)`
  頂点 `v` に `x` を足すクエリを登録する。償却 $O(1)$
- `void add_component_query(int v)`
  頂点 `v` が属する連結成分の総和クエリを登録する。償却 $O(1)$
- `vector<T> solve()`
  各総和クエリの答えを登録順に返す。期待時間 $O(N+(Q+M\log Q)\log N)$、領域 $O(N+Q+M\log Q)$

## 使い方
`T` の既定は `long long`。それより大きな総和を求める場合は、例えば `DynamicGraphVertexAddComponentSum<__int128>` を使う。
クエリを時系列順に `q` 個登録してから `solve()` を呼ぶ。同じクエリ列で `solve()` を繰り返し呼んでも結果は変わらない。

## 実装上の補足
辺の生存区間を時間セグメント木に登録し、連結成分を rollback Union-Find で管理する。
頂点加算は時刻順に葉で1回ずつ処理し、対象の頂点から根までの各ノードの部分木和を更新する。
