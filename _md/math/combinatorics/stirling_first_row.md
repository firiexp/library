---
title: 第一種Stirling数の列
documentation_of: //math/combinatorics/stirling_first_row.cpp
---

## 説明
固定した $n$ に対し、第一種 Stirling 数を $k = 0, \ldots, n$ について求める。
符号付き第一種 Stirling 数 $s(n, k)$ は下降階乗 $\prod_{i=0}^{n-1}(x - i)$、符号なし第一種 Stirling 数 $c(n, k)$ は上昇階乗 $\prod_{i=0}^{n-1}(x + i)$ の $x^k$ の係数に対応する。

## できること
$0 \le n \le 8{,}388{,}607$ とする。各係数は `998244353` で割った余りで返す。

- `vector<mint> stirling_first_row(int n)`
  $s(n, 0), \ldots, s(n, n)$ を返す。時間 $O(n \log n)$、領域 $O(n)$
- `vector<mint> stirling_first_row_unsigned(int n)`
  $c(n, 0), \ldots, c(n, n)$ を返す。時間 $O(n \log n)$、領域 $O(n)$

## 使い方
返り値の長さは $n + 1$ で、添字 $k$ が $x^k$ の係数に対応する。

```cpp
auto s = stirling_first_row(3);           // {0, 2, 998244350, 1}
auto c = stirling_first_row_unsigned(3);  // {0, 2, 3, 1}
```

## 実装上の補足
下降階乗では $d=-1$、上昇階乗では $d=1$ として、$P_m(x)=\prod_{i=0}^{m-1}(x+di)$ を作る。
Taylor シフトと多項式の積をそれぞれ NTT で計算し、$P_{2m}(x)=P_m(x)P_m(x+dm)$ で次数を倍にする。
残りの因子が少ないときは、一次式を順に掛けて変換長を抑える。
