---
title: min-plus畳み込み(Min-Plus Convolution)
documentation_of: //math/convolution/min_plus_convolution.cpp
---

## 説明
`c[k] = min_i (a[i] + b[k - i])` を計算する。
配列の凸性に応じて 3 種類の関数を使い分ける。
最小値を取る添字も必要な場合は `min_plus_convolution_argmin.cpp` を使う。

ここで凸とは、隣接差分が単調非減少であることを指す。

## できること
$N,M$ をそれぞれ `a`, `b` の長さとする。

- `vector<T> min_plus_convolution_arbitrary_convex(const vector<T>& a, const vector<T>& b)`
  `a` を任意列、`b` を凸列として min-plus 畳み込みを返す。計算量は $O((N + M) \log(N + M))$
- `vector<T> min_plus_convolution_convex_arbitrary(const vector<T>& a, const vector<T>& b)`
  `a` を凸列、`b` を任意列として min-plus 畳み込みを返す。計算量は $O((N + M) \log(N + M))$
- `vector<T> min_plus_convolution_convex_convex(const vector<T>& a, const vector<T>& b)`
  `a, b` を凸列として min-plus 畳み込みを返す。計算量は $O(N + M)$

## 使い方
凸性がある側に応じて関数を選ぶ。
どちらも空でなければ、返り値の長さは `a.size() + b.size() - 1`。

`T` は `+` と `<` が使える型を想定する。
空配列を渡したときは空配列を返す。

```cpp
vector<long long> a = {3, 1, 4};
vector<long long> b = {0, 1, 3, 6};  // 差分 1, 2, 3（凸）
auto c = min_plus_convolution_arbitrary_convex(a, b);  // {3, 1, 2, 4, 7, 10}
```
