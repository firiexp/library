---
title: Offline Dynamic Connectivity
documentation_of: //graph/dynamic/offlinedynamicconnectivity.cpp
---

## 説明
辺の追加・削除と、その時点の連結成分に関するクエリをオフラインで処理する。
各辺の生存区間を時間セグメント木に乗せ、DFS 中の状態を rollback 可能なデータ構造で持つ。

## できること
頂点数を $N$、時刻数を $Q$、辺の生存区間数を $K$、`build()` の時点で有効な辺の数を $M$ とする。

- `OfflineDynamicConnectivity dc(n, q)`
  頂点数 `n`、時刻数 `q` で初期化する。$O(N+\log Q)$
- `void insert(int t, int u, int v)`
  時刻 `t` に無向辺 $(u,v)$ を 1 本追加する。多重辺も追加できる。期待償却 $O(1)$
- `void erase(int t, int u, int v)`
  時刻 `t` に無向辺 $(u,v)$ を 1 本削除する。多重辺は 1 本だけ減る。存在する辺のみ指定する。期待償却 $O(1)$
- `void build()`
  登録済みの追加・削除から各辺の生存区間を構築する。期待時間 $O(Q+K\log Q+M\log M)$、領域 $O(N+Q+K\log Q)$
- `void run(F f)`
  内部の `UndoableUnionFind` を使って DFS し、各時刻で `f(t)` または `f(t, uf)` を呼ぶ。callback を除き $O(Q+K\log Q\log N)$
- `void dfs(Enter enter, Leave leave, Leaf leaf)`
  時間セグメント木を直接 DFS する。`enter(k, edges)` でノード進入、`leave(k, edges)` で離脱、`leaf(t)` で時刻 `t` を昇順に処理する。callback を除き $O(Q)$、列挙する辺は合計 $O(K\log Q)$ 個

## 使い方
単に連結判定だけをしたいなら `insert` / `erase` を全て登録して `build()` し、`run` で葉を処理する。
時刻は `0 <= t < q` とし、操作を時刻順に登録する。
削除しなかった辺は時刻 `q` の直前まで有効となる。
`run` の callback は UF の状態を変更しないこと。終了時には開始時の UF の状態へ戻る。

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

`dfs` の `k` は時間セグメント木のノード番号、`edges` はそのノードの時間区間全体で有効な辺の列を表す。
辺以外の rollback 付き状態も一緒に処理したいときに使う。

## 実装上の補足
`dfs` の `edges` は range-for と `size()` を使える読み取り専用の `EdgeRange` で、次の `build()` まで有効。
callback は `const auto&` で受け取り、DFS 中に登録内容を変更しない。
