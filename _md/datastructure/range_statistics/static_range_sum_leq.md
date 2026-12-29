---
title: 上限付き区間和と個数
documentation_of: //datastructure/range_statistics/static_range_sum_leq.cpp
---

## 説明
更新のない配列で、指定した区間のうち上限以下の要素の個数と和を求める。複数クエリをオフラインでまとめて処理し、答えを入力順に返す。

## できること
配列長を $N$、クエリ数を $Q$ とする。

- `void static_range_sum_leq<Sum = long long>(const vector<T>& a, int q, Next next, Emit emit)`
  `next()` で `q` 件のクエリ `(l, r, x)` を受け取り、半開区間 `[l, r)` 内で `x` 以下の要素の個数と和をクエリ順に `emit(count, sum)` へ渡す。`next`・`emit` の処理時間を除き、時間 $O((N+Q)\log N)$、領域 $O(N)$

## 使い方
`T` には `bool` を除く 64 ビット以下の整数型を使う。和の型 `Sum` を省略すると `long long` を使う。`Sum` が整数型なら、各クエリで求める和がその型に収まる必要がある。
`next()` は `tuple<int, int, T>` で `(l, r, x)`（$0 \le l \le r \le N$）を返し、`emit(int count, Sum sum)` で答えを受け取る。
複数のクエリを先に読み込む場合があるため、前の答えに依存しないクエリを渡す。

```cpp
vector<int> a = {3, 1, 4, 1};
vector<tuple<int, int, int>> queries = { {0, 4, 3}, {1, 3, 0} };
int i = 0;
auto next = [&]() { return queries[i++]; };
vector<pair<int, long long>> ans;
auto emit = [&](int count, long long sum) { ans.emplace_back(count, sum); };
static_range_sum_leq(a, queries.size(), next, emit); // ans = { {3, 5}, {0, 0} }
```

オンラインで処理する場合は `datastructure/wavelet_matrix/weighted_wavelet_matrix.cpp` を読み込み、`WeightedWaveletMatrix` の `count_sum_less_equal` を使う。

## 実装上の補足
クエリを最大 $4N$ 件ずつに分け、組ごとに上限の小さい順に処理する。上限以下になった要素を BIT の元の添字に追加し、区間内の個数と和を求める。

値が 8 種類以下なら、ブロックごとに各値の個数を記録する。配列が短い場合やクエリ数が少ない場合は、指定した区間を直接調べる。
