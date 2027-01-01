---
title: 区間内で k 番目に小さい値の一括計算
documentation_of: //datastructure/range_statistics/offline_range_kth_smallest.cpp
---

## 説明
更新のない配列について、各区間で小さい順に数えて $k$ 番目の値を求める。等しい値も重複して数える。

## できること
配列長を $N$、クエリ数を $Q$ とする。添字と順位は 0 始まりで、$0 \le l < r \le N$、$0 \le k < r - l$ を満たすこと。

- `vector<T> offline_range_kth_smallest(const vector<T>& values, const vector<array<int, 3>>& queries)`
  各クエリ `{l, r, k}` に対し、半開区間 $[l, r)$ で $k$ 番目に小さい値をクエリ順に返す。時間 $O((N + Q)\log N)$、領域 $O(N + Q)$
- `void offline_range_kth_smallest(const vector<T>& values, int q, Read read, Write write)`
  `read()` で `array<int, 3>` のクエリを `q` 個受け取り、同じ順に `write(x)` へ答えを渡す。入出力を除き時間 $O((N + Q)\log N)$、領域 $O(N + Q)$

## 使い方
クエリがすべて分かっているときに使う。前の答えに応じて次のクエリを決める場合は `WaveletMatrix` の `kth_smallest` を使う。

`T` はデフォルト構築と `<` による比較ができる型とする。

```cpp
vector<int> a = {4, 1, 4, 2, 7};
vector<array<int, 3>> queries = { {0, 5, 2}, {1, 4, 1}, {2, 5, 0} };
auto ans = offline_range_kth_smallest(a, queries);  // {4, 2, 2}
```

入出力を関数で渡す場合は、すべてのクエリを読み終える前に `write` が呼ばれることがある。

```cpp
int i = 0;
auto read = [&]() { return queries[i++]; };
vector<int> result;
offline_range_kth_smallest(a, 3, read, [&](int x) { result.push_back(x); });  // result = {4, 2, 2}
```

## 実装上の補足
座標圧縮した値を上位ビットから分け、各クエリの区間と順位をまとめて更新する。
異なる値が多いときは、区間に残った要素の順位をビットマスクで表し、下位ビットをまとめて求める。
