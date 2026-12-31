---
title: 整数畳み込み(2/3 NTT)
documentation_of: //math/convolution/integer_convolution.cpp
---

## 説明
整数列の畳み込みを整数値のまま求める。

## できること
入力列が空でないとき、出力長 $N$ は長さ $n,m$ の列の畳み込みで $n+m-1$、長さ $n$ の列の自己畳み込みで $2n-1$ となる。入力列のいずれかが空なら空配列を返す。

| 関数 | 対応する出力長 $N$ | 各出力係数の条件 |
| --- | --- | --- |
| `ArbitraryConvolution::convolution_i64` | $2^{24}$ 以下 | `long long` に収まる |
| `ArbitraryConvolution` の符号なし版 | $2^{24}$ 以下 | `unsigned long long` に収まる |
| `BoundedConvolution` の各関数 | $2^{21}$ 以下 | $998244353 \times 1004535809$ 未満 |

- `vector<long long> ArbitraryConvolution::convolution_i64(const vector<int>& a, const vector<int>& b)`
  符号付き整数列 `a` と `b` の畳み込みを返す。$O(N\log N)$
- `vector<unsigned long long> ArbitraryConvolution::convolution_u64(const vector<unsigned int>& a, const vector<unsigned int>& b)`
  `a` と `b` の畳み込みを返す。$O(N\log N)$
- `vector<unsigned long long> ArbitraryConvolution::square_u64(const vector<unsigned int>& a)`
  `a` の自己畳み込みを返す。$O(N\log N)$
- `vector<unsigned long long> BoundedConvolution::convolution_u64(const vector<unsigned int>& a, const vector<unsigned int>& b)`
  `a` と `b` の畳み込みを返す。$O(N\log N)$
- `vector<unsigned long long> BoundedConvolution::square_u64(const vector<unsigned int>& a)`
  `a` の自己畳み込みを返す。$O(N\log N)$

## 使い方
通常は `ArbitraryConvolution` を使い、負の値を含む列には `convolution_i64` を使う。`BoundedConvolution` は出力係数が上限未満と分かる場合に使う。
`BoundedConvolution` だけを使う場合は、`math/convolution/bounded_convolution.cpp` を include すると提出コードを短くできる。

```cpp
auto c = ArbitraryConvolution::convolution_i64({-3, 4}, {5, -6});  // {-15, 38, -24}
```

## 実装上の補足
積の項数が少ない場合は直接計算する。NTT を使う場合、`ArbitraryConvolution` は 3 素数、`BoundedConvolution` は係数の上界に応じて 1 素数または 2 素数を使う。
NTT を使うとき、`square_u64` の順変換は各素数につき 1 回で済む。
