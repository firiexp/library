---
title: 符号付き第一種Stirling数(k固定)
documentation_of: //math/combinatorics/stirling_first_column.cpp
---

## 説明
固定した $k$ に対し、下降階乗 $\prod_{j=0}^{i-1}(x-j)$ の $x^k$ の係数である符号付き第一種 Stirling 数 $s(i,k)$ を求める。

## できること
- `vector<mint> stirling_first_column(int n, int k)`
  $s(0,k),\ldots,s(n,k)$ を NTT の法 $p$（既定は `998244353`）で割った余りの列を返す。$i<k$ の要素は `0`。$0\le n<\min(2^{23},p)$、$k\ge 0$ とする。既定の法では時間 $O(n\log n)$、作業領域 $O(n)$

## 使い方
```cpp
auto s = stirling_first_column(5, 2);  // s[5] = mint(-50)
```

別の NTT 素数を使う場合は、`fps/internal/ntt_base.cpp` の `ntt_mod` と `ntt_root` を変更し、`mint` の法も合わせる。必要な長さの NTT が使えない場合の時間は $O(n^2)$。

## 実装上の補足
$k\le 24$ では漸化式 $s(i+1,j)=s(i,j-1)-i\,s(i,j)$ を使い、時間 $O(n)$ で求める。
$24<k<n$ では $H=-\log(1-x)/x$ とし、内部実装 `series_recurrence.cpp` で $Y=H^k$ の係数を求める。$D=x\frac{d}{dx}$ とすると次が成り立つ。

$$
DY=\bigl(1-(1-x)H\bigr)(D+k)Y,\qquad
s(k+i,k)=(-1)^i\frac{(k+i)!}{k!}[x^i]Y
$$
