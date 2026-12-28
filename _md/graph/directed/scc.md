---
title: 強連結成分分解(SCC)
documentation_of: //graph/directed/scc.cpp
---

## 説明
有向グラフを強連結成分に分解する。異なる成分を結ぶ辺では、始点の成分番号が終点の成分番号より小さい（トポロジカル順）。

## できること
頂点数を $N$、辺数を $M$ とする。

- `SCC scc(n, capacity)`
  $n$ 頂点のグラフを作る。頂点番号は $0$ から $n-1$ とする。辺の格納領域を `capacity` 本分だけ確保する。既定値は $0$。$O(1)$
- `void add_edge(int u, int v)`
  有向辺 `u -> v` を追加する。辺数の上限は `INT_MAX`。償却 $O(1)$
- `int build(bool build_dag = true)`
  強連結成分分解を実行して成分数を返す。`false` なら縮約 DAG を作らず `G_out` を空にする。時間・領域 $O(N+M)$
- `int operator[](int v) const`
  頂点 `v` の属する成分番号を返す。$O(1)$
- `graph_detail::BlockList<int> groups() const`
  成分ごとの頂点列を成分番号順に返す。各成分内の頂点番号は昇順に並ぶ。時間・領域 $O(N)$
- `vector<int> cmp`
  各頂点の成分番号を持つ
- `vector<int> sz`
  各成分の頂点数を持つ
- `graph_detail::BlockList<int> G_out`
  `G_out[c]` は成分 `c` から出る辺の行き先の成分番号を昇順で持つ。多重辺と自己ループは含まない

## 使い方
辺を追加したら、縮約 DAG を使う場合は `scc.build()`、成分番号や頂点列だけを使う場合は `scc.build(false)` を呼ぶ。
`groups()` の返り値と `G_out` は `size()` で列数を取得できる。`[]` で得た各列は読み取り専用で、`size()`、`empty()`、`begin()`、`end()`、`[]` を使える。

```cpp
SCC scc(3, 3);
scc.add_edge(0, 1);
scc.add_edge(1, 0);
scc.add_edge(1, 2);
int k = scc.build();
auto groups = scc.groups();
auto vertices = groups[scc[0]];
auto successors = scc.G_out[scc[0]];
```

## 実装上の補足
`build` は内部部品 `scc_detail::decompose` を使い、明示的なスタックで Tarjan 法を実行する。`groups()` の各列を参照する間は返り値を保持する。
`G_out` から取得した列は次の `build` で無効になる。
