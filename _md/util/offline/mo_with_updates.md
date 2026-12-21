---
title: 1点更新付きMo
documentation_of: //util/offline/mo_with_updates.cpp
---

## 説明
1点更新を含む配列への区間クエリをオフラインで処理する。

## できること
配列長を $N$、クエリ数を $Q$、クエリの最大時刻を $T$ とする。
各コールバックは $O(1)$ 時間で処理できるとする。

- `MoUpdateQuery(l, r, t, no)`
  先頭から `t` 件の更新を適用した時点の半開区間 `[l, r)` のクエリを作る。`no` はクエリ番号。$O(1)$
- `void mo_with_updates_solve(n, queries, add, erase, apply, undo, output, bucket_size = 0)`
  左右の端で共通の `add(i)` と `erase(i)` を使う。クエリを並べ替えて区間と時刻を移動し、各回答時に `output(no)` を呼ぶ。既定では時間 $O(Q\log(N+T)+N\sqrt Q+(N^2TQ^2)^{1/3}+T)$、作業領域 $O(Q)$
- `void mo_with_updates_solve(n, queries, add_left, add_right, erase_left, erase_right, apply, undo, output, bucket_size = 0)`
  左端と右端で別々の追加・削除操作を指定する。計算量は左右共通の形式と同じ。

## 使い方
配列と集計は更新前の時刻 `0`、空区間 `[0, 0)` から始める。各クエリは `0 <= l <= r <= n`、`t >= 0` を満たすものとする。

- `add(i)`・`erase(i)`（左右別なら `add_left`・`add_right`・`erase_left`・`erase_right`）：添字 `i` の要素を区間に追加するか、区間から削除する。
- `apply(k, l, r)`・`undo(k, l, r)`：0始まりの `k` 番目の更新を適用・取り消し、配列を更新する。更新位置が現在の区間 `[l, r)` に含まれる場合は集計も更新する。
- `output(no)`：現在の集計結果をクエリ番号 `no` の回答として保存する。

`bucket_size` を省略するか $0$ 以下にすると、両端と時刻の分布に応じて処理順を決める。
正の値 $B$ を指定すると、幅 $B$ のブロックを使う。幅を指定した場合、並べ替えは $O(Q\log Q)$ 時間、作業領域は $O(Q)$、両端の移動は合計 $O(QB+N^2/B)$ 回、時刻の移動は合計 $O(T(1+N/B)^2)$ 回。

配列の値と更新値を `swap` しておくと、`apply` と `undo` を同じ処理で書ける。

```cpp
vector<int> a{2, 5, 1};
vector<pair<int, int>> updates = { {1, 8}, {1, 3} };
vector<MoUpdateQuery> queries = { {0, 2, 1, 0}, {1, 3, 2, 1} };
vector<long long> ans(queries.size());
long long sum = 0;
auto add = [&](int i) { sum += a[i]; };
auto erase = [&](int i) { sum -= a[i]; };
auto change = [&](int k, int l, int r) {
    auto &[pos, value] = updates[k];
    if (l <= pos && pos < r) sum += (long long)value - a[pos];
    swap(a[pos], value);
};
mo_with_updates_solve(a.size(), queries, add, erase, change, change,
                      [&](int no) { ans[no] = sum; });  // ans = {10, 4}
```

## 実装上の補足
各クエリでは時刻を合わせてから両端を動かす。
既定ではクエリを3次元の点 $(l,r,t)$ とみなして座標の中央で再帰的に二分し、移動回数が最小になる向きで経路をつないだ後、隣接交換で微調整する。
`bucket_size` を指定した場合は左端ブロック、右端ブロック、時刻の順にソートし、後の2項目を蛇行順で処理する。
