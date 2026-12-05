---
title: 多次元配列の打ち切り畳み込み
documentation_of: //math/convolution/multivariate_convolution.cpp
---

## 説明
同じ形状の多次元配列を畳み込む。座標を軸ごとに足し、どれかの軸で範囲を超えた項は捨てる。

## できること
軸の数を $K$、各軸の長さを $n_d$、要素数を $N = \prod_d n_d$ とする。

- `vector<mint> multivariate_convolution(const vector<int>& shape, const vector<mint>& a, const vector<mint>& b)`
  `shape[d]` に正の長さ $n_d$を指定する。長さ $N$ の配列 `a` と `b` を受け取り、同じ形状の畳み込みを返す。時間 $O(K + KN\log N + K^2 N)$、追加領域 $O(KN)$

## 使い方
入力と出力は第 0 軸が最も速く変わる順に並べる。座標 $(i_0, \ldots, i_{K-1})$ の添字は $\sum_{d=0}^{K-1} i_d \prod_{j < d} n_j$ となる。

```cpp
vector<mint> a{1, 2, 0, 1, 0, 0}, b{0, 1, 0, 1, 0, 0};
auto c = multivariate_convolution({3, 2}, a, b);  // {0, 1, 2, 1, 3, 0}
```

0 次元では `shape` に空配列、`a` と `b` に長さ 1 の配列を渡す。
