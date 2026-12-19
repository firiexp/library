---
title: 強連結成分分解(SCC)
documentation_of: //graph/directed/scc.cpp
---

## 説明
有向グラフを強連結成分に分解する。異なる成分を結ぶ辺では、始点の成分番号が終点の成分番号より小さい（トポロジカル順）。

## できること
頂点数を $N$、辺数を $M$ とする。

- `SCC scc(n)`
  頂点数 `n` の有向グラフを作る（頂点番号は 0 始まり）。$O(N)$
- `void add_edge(int u, int v)`
  有向辺 `u -> v` を張る。償却 $O(1)$
- `int build(bool build_dag = true)`
  強連結成分分解を実行して成分数を返す。`false` なら縮約 DAG を作らず `G_out` を空にする。時間・領域 $O(N + M)$
- `int operator[](int v) const`
  頂点 `v` の属する成分番号を返す。$O(1)$
- `vector<vector<int>> groups() const`
  成分ごとの頂点列を成分番号順に返す。各成分内の頂点番号は昇順に並ぶ。$O(N)$
- `vector<int> cmp`
  各頂点の成分番号を持つ
- `vector<int> sz`
  各成分の頂点数を持つ
- `vector<vector<int>> G_out`
  `G_out[c]` に成分 `c` から出る辺の行き先の成分番号を昇順で持つ（多重辺・自己ループなし）

## 使い方
辺を追加したら、縮約 DAG を使う場合は `scc.build()`、成分番号や頂点列だけを使う場合は `scc.build(false)` を呼ぶ。

```cpp
SCC scc(3);
scc.add_edge(0, 1);
scc.add_edge(1, 0);
scc.add_edge(1, 2);
int k = scc.build();   // 2
auto g = scc.groups(); // { {0, 1}, {2} }
```

## 実装上の補足
Tarjan 法を非再帰（明示的スタック）で実行するため、深いグラフでもスタックオーバーフローしない。
