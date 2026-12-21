---
title: 整数集合の前後検索(FastSet)
documentation_of: //datastructure/ordered_set/fast_set.cpp
---

## 説明
$[0,N)$ の整数集合で、指定した値以上の最小要素と指定した値以下の最大要素を検索する。

## できること
- `FastSet s(n)` は空集合を作る。$O(N)$
- `FastSet s(present)` は `vector<bool>` の真の位置を集合に入れる。構築 $O(N)$
- `FastSet s(n, present)` は `present(i)` が真になる位置を集合に入れる。`present` は `unsigned` の添字を受け取り、`bool` に変換できる値を返す。判定が $O(1)$ なら構築は $O(N)$
- `insert(x)` / `erase(x)` で `x` を挿入 / 削除する。重複挿入・存在しない要素の削除は何もしない。$O(\log N)$
- `contains(x)` は `x` が集合に含まれるかを返す。$O(1)$
- `next(x)` は `x` 以上の最小要素を返す。存在しなければ `-1`。$O(\log N)$
- `prev(x)` は `x` 以下の最大要素を返す。存在しなければ `-1`。$O(\log N)$

## 使い方
更新と存在判定は `0 <= x < n`、`next` は `0 <= x <= n`、`prev` は `-1 <= x < n` を前提とする。
`next(n)` と `prev(-1)` は常に `-1`。
文字列 `bits` で `1` が現れる位置を初期集合にする例を示す。

```cpp
FastSet s(n, [&](unsigned i) { return bits[i] == '1'; });
int first = s.next(0);
int last = s.prev(n - 1);
```

## 実装上の補足
階層 bitset を使い、全階層を1本の配列に格納する。
`unsigned long long` が64ビットの環境で使える。
