---
title: 追加・削除クエリのオフライン処理
documentation_of: //util/offline/offline_time_intervals.cpp
---

## 説明
辺の追加・削除を含むグラフの連結性判定などを、rollback 可能なデータ構造でオフラインに処理する。
例えば、クエリ `l` で追加し、クエリ `r` で削除する辺は区間 `[l,r)` で有効なイベントとして登録する。
各クエリへの回答時には、その時点で有効なイベントだけが適用された状態になる。

イベントの適用順序が変わってもクエリの答えが変わらない操作を扱う。

## できること
空区間を除いた登録区間数を $K$、クエリ数を $Q$ とし、$M=\min(Q,K+1)$ とする。

- `OfflineTimeIntervals tm(q)`
  `q` 個のクエリを処理する。`q >= 0` とする。追加・削除もクエリ数に含める。$O(1)$
- `tm.add_interval(l, r, event_id)`
  半開区間 `[l,r)` で有効なイベント ID を登録する。`0 <= l <= r <= q` とする。空区間は無視し、同じ ID の複数区間も別々に適用する。償却 $O(1)$、登録内容の保持に $O(K)$ 領域
- `tm.run(snapshot, apply, rollback, answer)`
  登録した区間を処理し、`answer(t)` をクエリ番号順に呼ぶ。終了時には開始時の状態へ戻す。$Q=0$ ならコールバックを呼ばない。コールバックの処理を除いて時間 $O(Q+K\log(M+1))$、作業領域 $O(M+K\log(M+1))$

## 使い方
イベント本体は利用側の配列で保持する。次の 4 つの関数を `tm.run` に渡す。

- `snapshot()` は現在の状態を記録し、復元に使う値を返す。
- `apply(id)` は ID が `id` のイベントを適用する。
- `rollback(state)` は `snapshot()` の返り値 `state` を使って状態を戻す。
- `answer(t)` は状態の意味を変えずにクエリ `t` に答える。回答が不要なクエリでは何もしなくてよい。

```cpp
tm.add_interval(l, r, id);
tm.run([&] { return uf.get_state(); },
       [&](int id) { uf.unite(edges[id].u, edges[id].v, edges[id].w); },
       [&](int state) { uf.rollback(state); },
       [&](int t) { answer[t] = uf.consistent(); });
```

## 実装上の補足
区間をセグメント木の節点に分けて登録する。区間数が少ない場合は、区間の端点でクエリ列を分け、有効なイベントが変わらない範囲を 1 つの葉にまとめる。

状態を記録するのは根とイベントを登録した節点だけである。各節点の処理を終えると、その節点で記録した状態に戻す。
`snapshot` と `rollback` はそれぞれ $O(M)$ 回、`apply` は $O(K\log(M+1))$ 回、`answer` は $Q$ 回呼ぶ。
`apply` で毎回 1 件の履歴を追加する場合、`rollback` で取り消す履歴の総数は `apply` の呼び出し回数に等しい。
