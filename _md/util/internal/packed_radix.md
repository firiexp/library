---
title: 上位32ビットを使う安定基数ソート
documentation_of: //util/internal/packed_radix.cpp
---

## 説明
長方形の和集合の走査線処理、`StaticRectangleAddRectangleSum`、整数点群のドロネー三角形分割で使う内部部品。`uint64_t` の上位32ビットにキー、下位32ビットに要素番号を格納する。

## できること
`keys` の要素数を $N$ とする。

- `void packed_radix_detail::sort_by_high_word(vector<uint64_t>& keys, vector<uint64_t>& buf)`
  `keys` をキーの昇順に安定ソートする。`buf` は `keys` と異なる作業用配列を渡す。時間・作業領域ともに $O(N)$

## 実装上の補足
キーを下位から11ビット、11ビット、10ビットに分けて基数ソートする。
`buf` は続けてソートするときに再利用できる。
