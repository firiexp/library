---
title: 添字取得付きmin-plus畳み込み
documentation_of: //math/convolution/min_plus_convolution_argmin.cpp
---

## 説明
少なくとも一方が凸列のとき、2 列の min-plus 畳み込みと各最小値を取る添字を求める。
凸列とは、隣り合う要素の差が単調非減少の列をいう。

## できること
列 `a`, `b` の長さをそれぞれ $N,M$ とする。
`MinPlusArgmin<T>` は長さ $N+M-1$ の配列 `value` と `argmin` を持つ。
`value[k]` は $\min_{i+j=k}(a_i+b_j)$、`argmin[k]` はその最小値を取る `a` の添字 $i$。
入力の一方でも空なら両方の配列が空になる。

- `MinPlusArgmin<T> min_plus_argmin_arbitrary_convex(const vector<T>& a, const vector<T>& b)`
  `a` を任意列、`b` を凸列として計算する。最小値を取る組が複数あれば最小の $i$ を返す。$O(N+M)$
- `MinPlusArgmin<T> min_plus_argmin_convex_arbitrary(const vector<T>& a, const vector<T>& b)`
  `a` を凸列、`b` を任意列として計算する。最小値を取る組が複数あれば最大の $i$ を返す。$O(N+M)$
- `MinPlusArgmin<T> min_plus_argmin_convex_convex(const vector<T>& a, const vector<T>& b)`
  両方を凸列として計算する。最小値を取る組が複数あれば最小の $i$ を返す。$O(N+M)$

## 使い方
要素型 `T` には加算と大小比較ができる型を使い、要素は有限の値とする。
各組の和 `a[i] + b[j]` が `T` に、結果の長さが `int` に収まる必要がある。
`b` の添字は `k - argmin[k]` で求める。

```cpp
vector<long long> a = {3, 1, 4};
vector<long long> b = {0, 1, 3, 6};
auto res = min_plus_argmin_arbitrary_convex(a, b);
long long cost = res.value[4];  // 7
int i = res.argmin[4];  // 1
int j = 4 - i;  // 3
```
