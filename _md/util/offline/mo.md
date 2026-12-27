---
title: Mo's Algorithm
documentation_of: //util/offline/mo.cpp
---

## 説明
区間の両端への要素追加・削除で答えを更新できるとき、クエリを並べ替えてまとめて処理する。

## できること
配列長を $N$、クエリ数を $Q$、バケット幅を $B$ とする。
`mo_solve` では $Q$ が `uint32_t` に収まる必要がある。

- `MoQuery(l, r, no)`
  半開区間 `[l, r)` のクエリを作る。`no` はクエリ番号。$O(1)$
- `void mo_solve(n, queries, add, erase, output, bucket_size = 0)`
  左右共通の `add(i)`・`erase(i)` でクエリを並べ替えて処理し、各回答時に `output(no)` を呼ぶ。要素の追加・削除は合計 $O(QB+N^2/B)$ 回、並べ替えは $O(Q)$ 時間、作業領域は $O(Q)$
- `void mo_solve(n, queries, add_left, add_right, erase_left, erase_right, output, bucket_size = 0)`
  左端と右端で別々の追加・削除操作を指定して処理する。要素の追加・削除は合計 $O(QB+N^2/B)$ 回、並べ替えは $O(Q)$ 時間、作業領域は $O(Q)$
- `sort(qs.begin(), qs.end(), MoQuery::Order{B})`
  正のバケット幅 `B` を指定して、左端のブロック順・右端の蛇行順でクエリを手動ソートする。$O(Q\log Q)$

## 使い方
`mo_solve` に渡すクエリは `0 <= l <= r <= n` を満たすものとし、集計は空区間 $[0,0)$ から始める。
左右共通でよければ `add(i)`・`erase(i)` を渡し、転倒数など順序に依存する集計では `add_left`・`add_right`・`erase_left`・`erase_right` を別々に指定する。
回答は `output(no)` で元のクエリ番号に対応させて保存する。

```cpp
vector<int> a = {4, 1, 5};
vector<MoQuery> qs = { {1, 3, 0}, {0, 2, 1} };
vector<long long> ans(qs.size());
long long sum = 0;
mo_solve(a.size(), qs,
         [&](int i) { sum += a[i]; },
         [&](int i) { sum -= a[i]; },
         [&](int no) { ans[no] = sum; }); // ans = {6, 5}
```

`bucket_size` が正なら、その幅で `MoQuery::Order` に従って処理する。
省略または $0$ 以下なら $B=\max(1,\lfloor N/\sqrt Q\rfloor)$ とし、両端の移動量を減らすように順序を調整する。

## 実装上の補足
基数ソートで、左端のブロック番号、右端、左端をこの順に優先して昇順に並べる。
添字は固定長の整数で、各桁の集計表は $O(Q)$ 個の要素に収める。

幅を自動で決める場合は、各ブロックを先頭と末尾のどちらからたどるかを動的計画法で選ぶ。
ブロック内の移動量は向きを変えても同じなので、初期位置からの移動量とブロック間の移動量の和を最小にする。
最後に隣り合うクエリを順に調べ、交換すると移動量が減る場合に入れ替える。
