---
title: 重心分解クエリ補助(Centroid Query Helper)
documentation_of: //tree/centroid/centroid_decomposition_query_helper.cpp
---

## 説明
重心木を構築し、各頂点から重心祖先までの距離（木の辺数）を求める。
重心木の根と親子関係だけが必要な場合は、距離を保存しない `CentroidDecomposition` を使う。

## できること
頂点数を $N$ とする。

- `CentroidDecompositionQueryHelper cd(n)`
  頂点数 `n` の木を作る。$O(N)$
- `void add_edge(int u, int v)`
  頂点 `u` と `v` を無向辺で結ぶ。償却 $O(1)$
- `int build(int start = 0)`
  重心分解して木を作り、その根を返す。時間・領域 $O(N\log N)$
- `int build_from(const Graph& g, int start = 0)`
  $N$ 頂点の隣接リスト `g` から重心木を作り、その根を返す。時間・領域 $O(N\log N)$

どちらも空の木では `-1` を返す。森では `start` を含む連結成分だけを分解する。
未到達の頂点では `parent` と `depth` は `-1`、`tree`、`path`、`dist` の各行は空になる。

## 使い方
`build_from(g)` には `vector<vector<int>>` や、構築済みの `CentroidDecomposition` の `G` を渡せる。隣接リストを参照するのは構築中だけである。
構築後は `tree`、`parent`、`depth`、`path`、`dist` を参照する。

- `tree[c]`
  重心木での子の一覧。読み取り専用で、再構築後は行を取り直す
- `parent[c]`
  重心木での親重心。根なら `-1`
- `depth[c]`
  重心木での深さ
- `path[v][i]`
  頂点 `v` から見た `i` 番目の重心祖先。頂点自身から重心木の親をたどる順に入る
- `dist[v][i]`
  頂点 `v` から `path[v][i]` までの距離

## 例
最近点距離クエリは重心ごとに最良値を持てば書ける。

```cpp
const int INF = 1e9;
vector<int> best(n, INF);

auto add = [&](int v) {
    for (int i = 0; i < (int)cd.path[v].size(); ++i) {
        best[cd.path[v][i]] = min(best[cd.path[v][i]], cd.dist[v][i]);
    }
};

auto query = [&](int v) {
    int ans = INF;
    for (int i = 0; i < (int)cd.path[v].size(); ++i) {
        ans = min(ans, best[cd.path[v][i]] + cd.dist[v][i]);
    }
    return ans;
};
```

## 実装上の補足
各頂点の重心木での深さから祖先の個数を求め、祖先と距離をそれぞれ連続した配列に収める。
重心分解の最初の DFS で元の木の辺を記録する。辺を子から親、親から子の順にたどり、両端に共通する重心祖先までの距離を更新する。
