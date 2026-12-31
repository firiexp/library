---
title: 木上パスのMo
documentation_of: //tree/path/tree_mo.cpp
---

## 説明
木のパスに対するクエリを Mo でまとめて処理する。
パス上の色の種類数など、頂点 1 個の追加・削除で更新でき、順序に依存しない集計に使える。

## できること
頂点数を $N$、クエリ数を $Q$ とする。$2N - 1$ と $Q$ は `int` に収まり、各コールバックの処理は $O(1)$ とする。

- `tree_mo_solve(g, paths, add, erase, output, root=0)`
  `paths` の各 `(u, v)` について、両端を含むパス上の頂点だけが有効な状態で `output(id)` を 1 回呼ぶ。`id` は入力クエリ番号。時間 $O(N\sqrt Q+Q+N)$、領域 $O(N+Q)$
- `add(v)` / `erase(v)`
  元の頂点番号 `v` を追加・削除する。状態は空集合から始め、終了時も空集合に戻る

## 使い方
`g` は `vector<vector<int>>` の無向木、`paths` は `vector<pair<int,int>>` とする。
`root` と各端点は有効な頂点番号を指定する。
Euler Tour とバケット幅は内部で管理する。
両端が同じ場合や、一方が他方の祖先である場合もそのまま渡せる。
クエリ列が空なら、コールバックを呼ばずに終了する。このときは空グラフでもよい。

```cpp
tree_mo_solve(g, paths,
    [&](int v) { if (frequency[color[v]]++ == 0) ++distinct; },
    [&](int v) { if (--frequency[color[v]] == 0) --distinct; },
    [&](int id) { answer[id] = distinct; });
```

`output` は現在の集計状態を変更しない。呼び出し順はクエリ順とは限らない。

## 実装上の補足
両端が同じクエリを先に処理し、残りは Euler Tour の初出位置で並べ替える。
端点の移動では移動前後の頂点を結ぶ単純パス上だけを反復走査でたどるため、パスの向きに依存する集約には使えない。
