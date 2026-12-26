---
title: グラフの頂点列と辺列の一括格納
documentation_of: //graph/internal/block_list.cpp
---

## 説明
`SCC`、`offline_reachability`、`TwoSAT`、`TwoEdgeConnectedComponents`、`BridgeTree`、`BiconnectedComponents`、`BlockCutTree`、`GomoryHuTree`、`three_edge_connected_components` が使う内部部品。
`graph_detail::BlockList<T>` は複数の列の要素を1本の配列に格納する。
`CommonIntervalDecompositionTree` は子の頂点番号の列を返すときに `BlockList<int>::Row` を使う。

## できること
`graph_detail::BlockList<T> rows` の列数を $K$、全要素数を $N$ とする。`T` にはムーブ構築できる型を使う。

- `rows.reset(k, capacity)`
  すべての列を削除し、$k$ 列、合計 `capacity` 要素の領域を確保する。$O(K+N)$
- `rows.finish()`
  前の列の末尾から `data` の末尾までを新しい列とする。償却 $O(1)$
- `rows.allocate()`
  `ends` に指定した各列の長さに合わせて `data` を確保し、各列の先頭位置を `ends` に書き戻す。`T` のデフォルト構築が必要。$O(K+N)$
- `rows.size()`、`rows.empty()`
  `size()` は列数を返す。`empty()` は列が1つもなければ `true` を返す。$O(1)$
- `rows.begin()`、`rows.end()`
  範囲 `for` で各列を先頭から順に読み取るためのイテレータを返す。$O(1)$
- `rows[i]`
  $i$ 番目の列を読み取り専用の範囲として返す。`size()`、`empty()`、`begin()`、`end()`、`[]` を使える。$O(1)$

## 使い方
列を順に作るときは `reset` で容量を確保し、`data` に1列分を追加するたびに `finish()` を呼ぶ。空の列も `finish()` で区切る。
列の長さが先に分かるときは `ends` に各列の長さを入れて `allocate()` を呼ぶ。各要素を `data[ends[i]++]` に書き込んでから列を参照する。
配列を作り直すと以前に取得した範囲は無効になる。
