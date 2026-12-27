---
title: 第二種Stirling数(k固定)
documentation_of: //math/combinatorics/stirling_second_column.cpp
---

## 説明
分割数 $k$ を固定し、第二種 Stirling 数 $S(i,k)$ を $i=0$ から $n$ まで求める。
$S(i,k)$ は区別できる $i$ 個の要素を空でない $k$ 個の集合に分割する方法の数で、集合の並べ方は区別しない。

## できること
$k \ge 0$ とし、計算に使う素数 mod を $p$ とする。既定の $p=998244353$ では $0 \le n < 2^{23}$ とする。

- `vector<mint> stirling_second_column(int n, int k)`
  $S(i,k)\bmod p$ を $i=0$ から $n$ まで順に返す。$S(0,0)=1$ で、$i<k$ なら $S(i,k)=0$。$O(n\log n)$、$k$ が定数なら $O(n)$

## 使い方
```cpp
auto s = stirling_second_column(5, 2);  // s[5] = 15
```

別の NTT 素数を使うときは、`fps/internal/ntt_base.cpp` の `ntt_mod` にその素数、`ntt_root` に原始根を設定し、`mint` の mod を合わせる。

## 実装上の補足
$k$ が小さいときは通常母関数 $x^k/\prod_{j=1}^k(1-jx)$ の係数を区切って求め、分母を NTT で変換した結果を再利用する。
$k$ が $n$ に近いときは、指数型母関数 $(e^x-1)^k/k!$ を変形し、偶数次の項だけを持つ級数のべき乗を計算する。
素数 mod を変更した場合は、NTT の最大変換長を $L$ として $0 \le n < L$ とする。
