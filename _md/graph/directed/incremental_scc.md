---
title: 辺追加時の強連結成分の合流時刻
documentation_of: //graph/directed/incremental_scc.cpp
---

## 説明
有向グラフに辺を順に追加したとき、各辺の両端が初めて同じ強連結成分に入る時刻を一括で求める。

## できること
$N$ 頂点の番号を $0,\ldots,N-1$ とし、辺数を $M$ とする。時刻 $t$ は `edges` の先頭 $t$ 本を追加した時点を表す。

- `vector<int> incremental_scc(int n, const vector<pair<int, int>>& edges)`
  `edges[i] = {u, v}` を頂点 `u` から `v` への辺とする。返り値の `i` 番目は両端の合流時刻で、`edges[i]` を追加する前に合流していれば、その時刻を返す。自己ループは `0`、最後まで合流しない辺は `-1`。$O(N + M \log M)$

## 使い方
```cpp
vector<pair<int, int>> edges = {
    {0, 1}, {1, 2}, {2, 0}, {0, 2}, {2, 3}
};
auto time = incremental_scc(4, edges);  // {3, 3, 3, 3, -1}
```

## 実装上の補足
時刻に対する並列二分探索（分割統治）と、各段階での強連結成分の縮約により求める。
