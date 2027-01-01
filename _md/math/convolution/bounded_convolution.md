---
title: 上限付き整数畳み込み（2 素数 NTT）
documentation_of: //math/convolution/bounded_convolution.cpp
---

## 説明
符号なし整数列の畳み込みを求める。各出力係数が $998244353 \times 1004535809$ 未満と分かる場合に使う。

## できること
入力列のいずれかが空なら空配列を返す。入力列が空でないとき、列の長さを $n,m$、出力長を $N$ とする。$N \le 2^{21}$ が必要。

- `vector<unsigned long long> BoundedConvolution::convolution_u64(const vector<unsigned>& a, const vector<unsigned>& b)`
  `a` と `b` の畳み込みを返す。$N=n+m-1$。時間 $O(N\log N)$、作業領域 $O(N)$
- `vector<unsigned long long> BoundedConvolution::square_u64(const vector<unsigned>& a)`
  `a` の自己畳み込みを返す。$N=2n-1$。時間 $O(N\log N)$、作業領域 $O(N)$

## 使い方
```cpp
auto c = BoundedConvolution::convolution_u64({2, 3}, {4, 5});  // {8, 22, 15}
```

負の値を含む列や出力係数が上限以上になる列には `math/convolution/integer_convolution.cpp` の `ArbitraryConvolution` を使う。

## 実装上の補足
積の項数が少ない場合は直接計算し、それ以外では係数の上界に応じて 1 素数または 2 素数の NTT を使う。
入力の長さに大きな差がある場合は、長い列を分割して短い列の変換結果を再利用することがある。
