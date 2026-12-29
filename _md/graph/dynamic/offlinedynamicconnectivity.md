---
title: Offline Dynamic Connectivity
documentation_of: //graph/dynamic/offlinedynamicconnectivity.cpp
---

## 説明
辺の追加・削除と、その時点の連結成分に関するクエリをオフラインで処理する。
各辺の生存区間を時間セグメント木に登録し、DFS で節点を離れるたびに連結成分の状態を戻す。

## できること
頂点数を $N$、時刻数を $Q$、辺の生存区間数を $K$ とする。
多重辺は同じ端点間の本数が 0 本から 1 本になるたびに区間を 1 つ数える。
各生存区間を時間セグメント木で表し、全節点に登録する辺の延べ本数を $E$ とする。$E=O(K\log Q)$ である。
$Q \le 2^{30}$ とし、$K$ と $E$ は符号なし 32 ビット整数に収まる必要がある。
同時に存在する端点の組数と各組の辺の本数は `int` に収まる必要がある。

- `OfflineDynamicConnectivity dc(n, q)`
  頂点数 `n`、時刻数 `q` で初期化する。$O(N+\log Q)$
- `void insert(int t, int u, int v)`
  時刻 `t` に無向辺 $(u,v)$ を 1 本追加する。多重辺も追加できる。期待償却 $O(1)$
- `void erase(int t, int u, int v)`
  時刻 `t` に無向辺 $(u,v)$ を 1 本削除する。多重辺は 1 本だけ減る。存在する辺のみ指定する。期待償却 $O(1)$
- `void build()`
  各辺の生存区間を時間セグメント木に登録する。複数回構築する場合、領域の $E$ はそれまでの最大値とする。時間 $O(Q+K+E)$、全体の領域 $O(N+Q+K+E)$
- `void run(F f)`
  内部の `UndoableUnionFind` を使って DFS し、各時刻で `f(t)` または `f(t, uf)` を呼ぶ。コールバックの処理を除き $O(Q+E\log N)$
- `void dfs(Enter enter, Leave leave, Leaf leaf)`
  時間セグメント木を直接 DFS する。節点に入るときに `enter(k, edges)`、出るときに `leave(k, edges)` を呼ぶ。葉では `leaf(t)` を時刻順に呼ぶ。コールバックの処理を除き $O(Q)$

## 使い方
連結判定には `insert` と `erase` で操作を登録し、`build()` の後に `run` で各時刻の連結状態を調べる。
頂点番号は `0 <= u, v < n` とし、操作を時刻順に登録する。
時刻は `0 <= t <= q` とし、葉での処理は `0 <= t < q` で行う。
削除しなかった辺は時刻 `q` の直前まで有効となる。
`run` のコールバックでは `uf` の状態を変更しない。`run` が終わると `uf` は呼び出し前の状態に戻る。

```cpp
OfflineDynamicConnectivity dc(n, q);
for (int t = 0; t < q; ++t) {
    if (add_query) dc.insert(t, u, v);
    if (erase_query) dc.erase(t, u, v);
}
dc.build();
dc.run([&](int t, UndoableUnionFind &uf) {
    answer[t] = uf.same(s[t], target[t]);
});
```

`dfs` の `k` は時間セグメント木の節点番号、`edges` はその節点の時間区間全体で有効な辺の列を表す。
辺と一緒に別のデータ構造を更新したり、元の状態に戻したりするときに使う。

## 実装上の補足
`dfs` の `edges` は range-for と `size()` を使える読み取り専用の `EdgeRange` で、次の `build()` まで有効。
各節点では、削除した辺を生存区間が終わった順に列挙し、残った辺を端点の辞書順に列挙する。
コールバックでは `edges` を `const auto&` で受け取り、DFS 中に登録内容を変更しない。
