---
title: 部分集合畳み込み(Subset Convolution)
documentation_of: //math/convolution/subset_convolution.cpp
---

## 説明
集合をビットマスクで表し、各集合 $S$ について部分集合畳み込み
$$
c[S] = \sum_{U \subseteq S} a[U] b[S \setminus U]
$$
を求める。

## できること
- `vector<T> subset_convolution(vector<T> a, vector<T> b)`
  部分集合畳み込み $c$ を返す。結果の長さは入力の最大長以上の最小の 2 冪とし、入力配列の不足部分は 0 で補う。両方空なら長さ 1 の零配列を返す。結果の長さを $N = 2^n$ として時間 $O(n^2 N)$、領域 $O(nN)$

## 使い方
典型的には bitmask DP の畳み込みに使う。

`T` には `+=`、`-=`、`*` が必要。加法は可換群をなし、乗法は加法に対して分配的であること。
乗法の可換性は不要で、各項は `a[U] * b[S ^ U]` の順で計算する。

```cpp
vector<long long> a = {1, 2, 3, 4};
vector<long long> b = {1, 1, 1, 1};
auto c = subset_convolution(a, b);  // {1, 3, 4, 10}
```

## 実装上の補足
`modint<M>` では $1 \le M \le 2^{31}$ の範囲で、$n \le 6$ なら部分集合を直接列挙する。
AVX2 に対応する環境では、変換と積和を AVX2 で並列化する。
